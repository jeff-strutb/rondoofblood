; asm/rondo/menu/continue_screen.s converted for the SA-1: the continue screen's steps, its letters' decisions and its menu. The letters' cells are
; native SNES sprite cells (snes/engine/menu_continue.s: ClearVramRows, WriteLetterRow, MariaLetterReveal, ContinueWaitMaria, on snes/native/sprites.s); the
; menu's blanked line and the palette fade are menu_continue.s's too (snes/game/hw/continue_screen.txt).
; Conventions: snes/game/player_input.s head; snes/game/huc.inc, snes/game/slot.inc.

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"

.export ContinueFrame, ContinueFrameMaria, ContinueBegin, ContinueStartRichter, ContinueWaitRichter, RichterLetterStep
.export LetterPlace, ContinueStartMaria, MariaLetterStep, StretchLetterPlanes, CopyLetterPlaneColumn, TurnLetterPlanes
.export TransposeLetterTiles, TransposeTileGroup, TransposeTile, TransposeTileMirrored, StoreTileRows, ContinueClear
.export ContinueMenu, ContinueCursorBlink, ClearLetterPlaneByte

.segment "CODE"
.a8
.i8


; The continue screen's tables (the kernel's start loads this overlay: bank $75 at $8000, and the letters' patterns in bank $78).
; @disc load scene
; @disc code ContinueStepsRichter 75:800B 6
; @disc code ContinueStepsMaria 75:801A 6
; @disc bytes ContinueMovesTwo 75:8492 4
; @disc bytes ContinueMovesThree 75:8496 5
; @disc bytes ContinueCursorRows 75:849B 3
; @disc bytes ContinueVoices 75:849E 2
; @disc bytes ContinueBlinkScripts 75:84BE 10
; The eight letters' patterns, $80 bytes a letter: Richter's (the original's $B754 of the bank the letters' bank pair maps) and Maria's ($BB54).
; @disc bytes ContinueRichterPatterns 78:B754 1024
; @disc bytes ContinueMariaPatterns 78:BB54 1024


; @original ContinueFrame 75:8000
; WHAT IT DOES: The continue screen's frame, which ModeDead calls: runs the step of zGameSubMode, Richter's or Maria's.
; HOW: The sub-mode doubled indexes ContinueStepsRichter ($800B) or, when zCharacter is not zero, ContinueStepsMaria
; ($801A, through ContinueFrameMaria): Richter's set-up and message, or Maria's; then the fade, the clearing, the
; menu's showing and the menu, the same for both.
; Entry: Y the caller's (ContinueFade takes it as a script). Exit: as the step leaves them.
ContinueFrame:
.a8
.i8
    lda <zGameSubMode
    asl a
    tax
    lda <zCharacter
    bne ContinueFrameMaria
    jmp (ContinueStepsRichter,x)

; @original ContinueFrameMaria 75:8017
; WHAT IT DOES: The continue screen's step for Maria: the JMP through ContinueStepsMaria by the doubled sub-mode.
; HOW: JMP (ContinueStepsMaria,X): the word's two bytes read, low then high, and the C of the routine there run.
; Entry: X the doubled sub-mode. Exit: as the step leaves them.
ContinueFrameMaria:
.a8
.i8
    jmp (ContinueStepsMaria,x)

; @original ContinueBegin 75:8026
; WHAT IT DOES: The continue screen's first step for either character: its music, the stage value cleared, the
; letters' VRAM ($6E00, eight rows) cleared, and zTemp10 set to the last letter.
; HOW: SoundCommand $61, STZ zRasterStage, ClearVramRows, zTemp10 7.
; Entry: X and Y the caller's (SoundCommand is called with them). Exit: A 7, X 0, Y $6E, N and Z from 7; C and V as
; SoundCommand left them.
ContinueBegin:
.a8
.i8
    lda #$61
    CALL VecSoundCommand
    stz <zRasterStage
    ldx #$00
    ldy #$6E
    lda #$08
    CALL ClearVramRows
    lda #$07
    sta <zTemp10
    rts

; @original ContinueStartRichter 75:803B
; WHAT IT DOES: Richter's set-up: ContinueBegin, then his eight letters as objects (frame $0D up, sprite set 5, at
; X $48, Y $59), each letter's step count twice its number, the message script started, the screen's timer set ($C0
; frames, one round) and the next sub-mode.
; HOW: zTemp10 counts the letters down from 7 and is read again for each; ClearObject; StartScriptSlot0Kind1.
; A letter's place is set by 16-bit stores ($0048, $0059: the slot was cleared just before, so the high bytes are zero as before); A, N, Z differ and the loop's DEC sets them.
; Entry: X and Y the dispatch's (for ContinueBegin). Exit: A $C0, X 0, Y $0D, N and Z from the sub-mode's INC, C 0, V 0.
ContinueStartRichter:
.a8
.i8
    jsr ContinueBegin
ContinueStartRichter_at0:
    ldx <zTemp10
    CALL VecClearObject
    txa
    asl a
    sta OBJ_WORK_D,x
    txa
    clc
    adc #$0D
    sta OBJ_FRAME,x
    lda #$05
    sta OBJ_SPRITE_SET,x
    txa
    asl a
    tay
    rep #$20
.a16
    lda #$0048
    sta OBJ_X,y
    lda #$0059
    sta OBJ_Y,y
    sep #$20
.a8
    dec <zTemp10
    bpl ContinueStartRichter_at0
    lda #$0D
    CALL VecStartScriptSlot0Kind1
    lda #$01
    sta OBJ_WORK_F
    lda #$C0
    sta OBJ_WORK_E
    inc <zGameSubMode
    rts

; @original ContinueWaitRichter 75:8074
; WHAT IT DOES: Richter's message, a frame: RUN once the last letter is done goes on at once; otherwise every letter
; steps, the last one's count goes from $10 to $11 (done), and once it is done the screen's timer runs (at $8087,
; which Maria's step shares); its end goes on.
; HOW: BiosJoyTrigger's RUN bit and the last letter's life_timer; RichterLetterStep for letters 7 down to 0.
; Entry: nothing. Exit: on: A $11, C 1, N and Z from the sub-mode's INC, X, Y and V kept; else X $FF and A, Y, C and V
; as the last letter's step and what followed leave them (the count's compare, its INC or the timer's DEC).
ContinueWaitRichter:
.a8
.i8
    lda BiosJoyTrigger
    and #$08
    beq ContinueWaitRichter_at0
    lda OBJ_WORK_D+7
    cmp #$11
    bne ContinueWaitRichter_at0
ContinueWaitRichter_at1:
    stz <zField80
    inc <zGameSubMode
    rts
ContinueWaitRichter_at3:
    dec OBJ_WORK_E
    bne RichterLetterStep_at0
    dec OBJ_WORK_F
    bne RichterLetterStep_at0
    bra ContinueWaitRichter_at1
ContinueWaitRichter_at0:
    ldx #$07
ContinueWaitRichter_at2:
    jsr RichterLetterStep
    dex
    bpl ContinueWaitRichter_at2
    lda OBJ_WORK_D+7
    cmp #$11
    beq ContinueWaitRichter_at3
    cmp #$10
    bne RichterLetterStep_at0
    inc OBJ_WORK_D+7
    rts

; @original RichterLetterStep 75:80A9
; WHAT IT DOES: One frame of one of Richter's letters. A letter not started waits out its step count, moving 8
; pixels right a step, and starts at zero; a started one, until 16 steps, writes four words of its pattern (columns
; $0F, $1F, $2F, $3F less the steps), moves a pixel down and counts a step.
; HOW: OBJ state, life_timer, x_lo and y_lo of the letter's slot; LetterPlace; the pattern from $B754 in the letters'
; The pattern pointer zTemp08-09 gets the table's address by one 16-bit add (C, V, N as the original; Z, A differ and are not read: A is loaded next); OBJ_X's and OBJ_Y's low bytes are stepped alone (no carry into the high byte): 8-bit, the slot doubled with Y or X pushed and pulled back.
; bank; WriteLetterColumn four times.
; Entry: X the letter. Exit: not started, count zero: A 0, N and Z from the state's INC; counting: A the new X, C and
; V from its add, N and Z from the count's DEC; started, 16 steps or more: A the count, N, Z and C from CMP #$10;
; writing: as the last WriteLetterColumn, N and Z from the count's INC. X kept; Y kept but where it writes.
RichterLetterStep:
.a8
.i8
    lda OBJ_STATE,x
    bne RichterLetterStep_at1
    lda OBJ_WORK_D,x
    bne RichterLetterStep_at2
    inc OBJ_STATE,x
    rts
RichterLetterStep_at2:
    phy
    txa
    asl a
    tay
    lda OBJ_X,y
    clc
    adc #$08
    sta OBJ_X,y
    ply
    dec OBJ_WORK_D,x
RichterLetterStep_at0:
    rts
RichterLetterStep_at1:
    lda OBJ_WORK_D,x
    cmp #$10
    bcs RichterLetterStep_at0
    jsr LetterPlace
    CALL WriteLetterRow         ; the four WriteLetterColumn words (columns $0F $1F $2F $3F less the step = row 15 - step of the four planes) as one row of the SNES cell
    php
    pha
    phx
    txa
    asl a
    tax
    inc OBJ_Y,x
    plx
    pla
    plp
    inc OBJ_WORK_D,x
    rts

; @original LetterPlace 75:811F
; WHAT IT DOES: Finds a letter's places: its VRAM address in zTemp00 and zTemp01 ($6E00 plus $40 words a letter) and
; its pattern's offset in zTemp08 and zTemp09 ($80 bytes a letter), and maps the letters' bank pair ($10 above the
; RAM base bank) into MPR5 and MPR6.
; HOW: The letter's bits shifted into the low bytes with LSR and ROR; the high bytes added.
; zTemp00-01 = the letter * $40 + $6E00 and zTemp08-09 = the letter * $80 are made as 16-bit words (the 8-bit shift chains' carries become the word); the exit's A, N, Z, C are not read by either caller (both load A and CLC next), so they are not reproduced.
; Entry: X the letter. Exit: zTemp00-01 and zTemp08-09 set; A, N, Z, C not kept (no caller reads them). X and Y kept.
LetterPlace:
.a8
.i8
    rep #$20
.a16
    txa
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    sta <zTemp08
    clc
    adc #$6E00
    sta <zTemp00
    lda <zTemp08
    asl a
    sta <zTemp08
    sep #$20
.a8
    rts

; @original ContinueStartMaria 75:814A
; WHAT IT DOES: Maria's set-up: ContinueBegin, then her eight letters as objects (frame $0D up, sprite set 5, 16
; pixels apart from X $48, at Y $68), the message script started, the screen's timer set ($10 frames, one round),
; the first letter started and the next sub-mode.
; HOW: zTemp10 counts the letters down from 7 and is read again for each; ClearObject; StartScriptSlot0Kind1.
; A letter's place is set by 16-bit stores (X zero-extended from the byte sum; Y $0068; the slot was cleared just before, so the high bytes are zero as before); A, N, Z differ and the loop's DEC sets them.
; Entry: X and Y the dispatch's (for ContinueBegin). Exit: A $10, X 0, Y $0D, N and Z from the sub-mode's INC, C 0, V 0.
ContinueStartMaria:
.a8
.i8
    jsr ContinueBegin
ContinueStartMaria_at0:
    ldx <zTemp10
    CALL VecClearObject
    txa
    clc
    adc #$0D
    sta OBJ_FRAME,x
    txa
    asl a
    asl a
    asl a
    asl a
    clc
    adc #$48
    pha
    txa
    asl a
    tay
    pla
    rep #$20
.a16
    and #$00FF
    sta OBJ_X,y
    lda #$0068
    sta OBJ_Y,y
    sep #$20
.a8
    lda #$05
    sta OBJ_SPRITE_SET,x
    dec <zTemp10
    bpl ContinueStartMaria_at0
    lda #$0D
    CALL VecStartScriptSlot0Kind1
    lda #$01
    sta OBJ_WORK_F
    lda #$10
    sta OBJ_WORK_E
    inc OBJ_STATE
    inc <zGameSubMode
    rts

; @original MariaLetterStep 75:81E0
; WHAT IT DOES: One frame of one of Maria's letters: a letter in state 1 turns a step (MariaLetterReveal of its
; pattern from $BB54), and at its 32nd step it is done (state 2) and the next letter starts.
; HOW: OBJ state and life_timer; LetterPlace; the pattern's address added; the next slot's state counted up.
; The pattern pointer zTemp08-09 gets the table's address by one 16-bit add (C, V, N as the original; Z, A differ and are not read: CALL MariaLetterReveal follows, then A is loaded).
; Entry: X the letter. Exit: not turning: A the state, or the state less one, N and Z from it, Y, C and V kept;
; turning: A the count, N, Z and C from CMP #$20, Y and V as MariaLetterReveal left them; done: A $20, C 1, N and Z
; from the next letter's INC. X kept.
MariaLetterStep:
.a8
.i8
    lda OBJ_STATE,x
    beq ContinueWaitMaria_at6
    dec a
    bne ContinueWaitMaria_at6
    jsr LetterPlace
    CALL MariaLetterReveal      ; the letter's SNES cell (the build's of 78:BB54 + letter * $80) turned a step into its slot (snes/engine/menu_continue.s)
    lda OBJ_WORK_D,x
    cmp #$20
    bne ContinueWaitMaria_at6
    inc OBJ_STATE,x
    inc OBJ_STATE+1,x
    rts
ContinueWaitMaria_at6:           ; the rts the original shares with ContinueWaitMaria
    rts

; @original StretchLetterPlanes 75:8260
; WHAT IT DOES: Stretches the letter in StageMaskBuffer out from its middle: for columns 7 down to 0, a running sum
; of the step that carries copies the column to the next one out (and its mirror, 15 less each), and the columns
; left over at the middle are cleared.
; HOW: The step in zPlaneStep; CopyLetterPlaneColumn twice a carry, the registers kept on the stack across;
; ClearLetterPlaneByte for both halves of each column left, zPlaneRowsLeft counting the rows.
; Entry: A the step, X the caller's (kept). Exit: X kept, N and Z from it; Y $FF; A $FF when no column was left,
; else 8; C and V from the last add.
StretchLetterPlanes:
.a8
.i8
    phx
    sta <zPlaneStep
    ldy #$07
    ldx #$07
StretchLetterPlanes_at1:
    clc
    adc <zPlaneStep
    bcc StretchLetterPlanes_at0
    pha
    jsr CopyLetterPlaneColumn
    phx
    phy
    txa
    eor #$0F
    tax
    tya
    eor #$0F
    tay
    jsr CopyLetterPlaneColumn
    ply
    plx
    dey
    pla
StretchLetterPlanes_at0:
    dex
    bpl StretchLetterPlanes_at1
    tya
    bmi StretchLetterPlanes_at2
    eor #$0F
    tax
StretchLetterPlanes_at4:
    phx
    phy
    lda #$08
    sta <zPlaneRowsLeft
StretchLetterPlanes_at3:
    jsr ClearLetterPlaneByte
    SXY_KEEP
    jsr ClearLetterPlaneByte
    SXY_KEEP
    dec <zPlaneRowsLeft
    bne StretchLetterPlanes_at3
    ply
    plx
    inx
    dey
    bpl StretchLetterPlanes_at4
StretchLetterPlanes_at2:
    plx
    rts

; @original ClearLetterPlaneByte 75:82A4
; WHAT IT DOES: Clears one byte of StageMaskBuffer and moves X a row (16) on.
; HOW: The original's SAX pair is a PHA / TXA ... TAX / PLA; the add's C and V stay, N and Z come from the restored A (no caller reads them).
; Entry: X the byte. Exit: X 16 on, C and V from that add. A and Y kept.
ClearLetterPlaneByte:
.a8
.i8
    jsr LetterClrX
    pha
    txa
    clc
    adc #$10
    tax
    pla
    rts

; @original CopyLetterPlaneColumn 75:82AD
; WHAT IT DOES: Copies a column of StageMaskBuffer's eight 16-byte rows to another column.
; HOW: X and Y kept on the stack; zPlaneRowsLeft counts the rows; both move a row with CLC, ADC #$10.
; Entry: X the source column, Y the destination's. Exit: A Y plus $80, C and V from the last add, N and Z from X. X
; and Y kept.
CopyLetterPlaneColumn:
.a8
.i8
    phx
    phy
    lda #$08
    sta <zPlaneRowsLeft
CopyLetterPlaneColumn_at0:
    jsr LetterGetX
    jsr LetterPutY
    txa
    clc
    adc #$10
    tax
    tya
    clc
    adc #$10
    tay
    dec <zPlaneRowsLeft
    bne CopyLetterPlaneColumn_at0
    ply
    plx
    rts

; @original TurnLetterPlanes 75:82CA
; WHAT IT DOES: Stretches the letter's tiles along the other axis: transposes them, stretches, transposes back.
; HOW: X and the step kept on the stack; TransposeLetterTiles, StretchLetterPlanes, TransposeLetterTiles.
; Entry: A the step, X the caller's (kept). Exit: X kept, N and Z from it; A zTemp0F, Y $80, C 1, V from the stretch.
TurnLetterPlanes:
.a8
.i8
    phx
    pha
    jsr TransposeLetterTiles
    pla
    jsr StretchLetterPlanes
    jsr TransposeLetterTiles
    plx
    rts

; @original TransposeLetterTiles 75:82D8
; WHAT IT DOES: Transposes all sixteen tiles of StageMaskBuffer, four groups of four.
; HOW: Y 0; TransposeTileGroup three times by JSR and the fourth by running into it.
; Entry: nothing. Exit: A zTemp0F, X 8, Y $80, N 0, Z 1, C 1. V kept.
TransposeLetterTiles:
.a8
.i8
    CLY_KEEP
    jsr TransposeTileGroup
    jsr TransposeTileGroup
    jsr TransposeTileGroup

; @original TransposeTileGroup 75:82E2
; WHAT IT DOES: Transposes four tiles from Y: the first and last straight, the middle two mirrored.
; HOW: TransposeTile, TransposeTileMirrored twice, then the tail JMP to TransposeTile. Each leaves Y eight on.
; Entry: Y the first row. Exit: as StoreTileRows, Y 32 on.
TransposeTileGroup:
.a8
.i8
    jsr TransposeTile
    jsr TransposeTileMirrored
    jsr TransposeTileMirrored
    jmp TransposeTile

; @original TransposeTile 75:82EE
; WHAT IT DOES: Transposes the 8 by 8 bit tile of StageMaskBuffer at Y: row r's bit 7 - c goes to row c's bit r.
; HOW: Each row shifted out with ASL into zTemp08 to zTemp0F by ROL <$08,X, X up; StoreTileRows puts them back.
; zTransposeRowsLeft counts the rows; Y is kept on the stack.
; Entry: Y the first row. Exit: as StoreTileRows.
TransposeTile:
.a8
.i8
    phy
    lda #$08
    sta <zTransposeRowsLeft
TransposeTile_at1:
    ldx #$00
    jsr LetterGetY
TransposeTile_at0:
    asl a
    rol <zTemp08,x
    inx
    cpx #$08
    bne TransposeTile_at0
    iny
    dec <zTransposeRowsLeft
    bne TransposeTile_at1
    ply
    jsr StoreTileRows
    rts

; @original TransposeTileMirrored 75:8309
; WHAT IT DOES: As TransposeTile, the bits gathered the other way: row r's bit 7 - c goes to row 7 - c's bit 7 - r.
; HOW: Each row shifted out with ASL into zTemp0F down to zTemp08 by ROR <$08,X, X down; StoreTileRows.
; Entry: Y the first row. Exit: as StoreTileRows.
TransposeTileMirrored:
.a8
.i8
    phy
    lda #$08
    sta <zTransposeRowsLeft
TransposeTileMirrored_at1:
    ldx #$07
    jsr LetterGetY
TransposeTileMirrored_at0:
    asl a
    ror <zTemp08,x
    dex
    bpl TransposeTileMirrored_at0
    iny
    dec <zTransposeRowsLeft
    bne TransposeTileMirrored_at1
    ply
    jsr StoreTileRows
    rts

; @original StoreTileRows 75:8323
; WHAT IT DOES: Puts the eight bytes zTemp08 to zTemp0F back into StageMaskBuffer from Y on.
; HOW: LDA <$08,X and STA abs,Y for X 0 to 7.
; Entry: Y the first row. Exit: A zTemp0F, X 8, Y eight on, N 0, Z 1, C 1. V kept.
StoreTileRows:
.a8
.i8
    ldx #$00
StoreTileRows_at0:
    lda <zTemp08,x
    jsr LetterPutY
    iny
    inx
    cpx #$08
    bne StoreTileRows_at0
    rts

; The letter buffer StageMaskBuffer holds Maria's letter in the SNES cell's own byte order (MariaLetterReveal, snes/engine/menu_continue.s); the routines above keep
; the original's index arithmetic (byte = column + 16 * row: column the pixel row, row plane * 2 + side) and reach each byte at the place the build gives it
; (SprLetterBufOff, tools/snes/native/sprites.py: the original's buffer index -> the SNES cell's byte). Each keeps X, Y and the flags of the access as a LDA/STA would
; not: N and Z are from the last of their own loads (no caller reads them: the original's following instruction sets them).
; A := the byte of index X. X, Y kept.
LetterGetX:
.a8
.i8
    phx
    lda f:SprLetterBufOff,x
    tax
    lda StageMaskBuffer,x
    plx
    rts
; A := the byte of index Y. X, Y kept.
LetterGetY:
.a8
.i8
    phx
    tyx
    lda f:SprLetterBufOff,x
    tax
    lda StageMaskBuffer,x
    plx
    rts
; The byte of index Y := A. A, X, Y kept.
LetterPutY:
.a8
.i8
    phx
    pha
    tyx
    lda f:SprLetterBufOff,x
    tax
    pla
    sta StageMaskBuffer,x
    plx
    rts
; The byte of index X := 0. A, X, Y kept.
LetterClrX:
.a8
.i8
    phx
    pha
    lda f:SprLetterBufOff,x
    tax
    stz StageMaskBuffer,x
    pla
    plx
    rts

; @original ContinueClear 75:83D8
; WHAT IT DOES: Clears the stage away for the menu: the enemy slots, zField90 and zField91, the raster effect, the
; scroll, object 8 and objects $54-$57; then the menu's list channel and its cursor (object 8: frame 4, sprite set
; 3, X $4F) on the first choice.
; HOW: ClearEnemySlots; ClearObject; a CPX #$10 and BPL after slot 8, which ends the loop at once (9 less 16 is
; ScrollX and ScrollY (element 0) are cleared by 16-bit STZ; the cursor's X ($004F, object 8 cleared by the loop above) is one 16-bit store: A, N, Z differ and ContinueMenu_at0 loads A next.
; negative); StartListChannel0Kind2 $6C; ContinueChoice 0, and the cursor's row from ContinueCursorRows.
; Entry: X the dispatch's (ClearEnemySlots keeps it on the stack), Y the dispatch's. Exit: A the cursor's row, N and Z
; from it, X the choice, C 1. Y and V kept.
ContinueClear:
.a8
.i8
    CALL VecClearEnemySlots
    stz <zField90
    stz <zField91
    stz <zRasterEffect
    rep #$20
.a16
    stz ScrollX
    stz ScrollY
    sep #$20
.a8
    ldx #$08
ContinueClear_at0:
    CALL VecClearObject
    inx
    cpx #$10
    bpl ContinueClear_at0
    ldx #$54
ContinueClear_at1:
    CALL VecClearObject
    inx
    cpx #$58
    bne ContinueClear_at1
    inc <zGameSubMode
    lda #$6C
    CALL VecStartListChannel0Kind2
    lda #$04
    sta OBJ_FRAME+8
    lda #$03
    sta OBJ_SPRITE_SET+8
    rep #$20
.a16
    lda #$004F
    sta OBJ_X+16
    sep #$20
.a8
    stz ContinueChoice
    bra ContinueMenu_at0

; @original ContinueMenu 75:843E
; WHAT IT DOES: The menu, a frame: the cursor blinks; I or RUN chooses (the character's voice, the music stopped, and
; zModeDone counted up for ModeDead); UP, DOWN or SELECT moves the choice (through two choices, or three when there
; is a third), restarts the menu's script for it, sounds the move and puts the cursor on its row.
; HOW: ContinueCursorBlink; BiosJoyTrigger; ContinueMovesTwo or ContinueMovesThree by the choice (two on for any key
; but UP); StartScriptSlot0Kind1 $0E plus the choice; SoundCommand 1; ContinueVoices by zCharacter; SoundCommand $FF.
; SoundCommand keeps X and Y, so the second call has the first one's.
; Entry: Y the dispatch's. Exit: idle: A 0, N 0, Z 1, X, Y, C and V as ContinueCursorBlink left them; moved: A the
; row, N and Z from it, X the choice, Y the choice plus $0E, C and V as SoundCommand left them; chosen: as
; SoundCommand $FF left them, X zCharacter, N and Z from zModeDone's INC.
ContinueMenu:
.a8
.i8
    jsr ContinueCursorBlink
    lda BiosJoyTrigger
    and #$09
    bne ContinueMenu_at1
    lda BiosJoyTrigger
    and #$54
    beq ContinueMenu_at2
    ldx ContinueChoice
    and #$10
    bne ContinueMenu_at3
    inx
    inx
ContinueMenu_at3:
    lda <zStage
    beq ContinueMenu_at4
    lda ProgressCharacter
    lsr a
    bcc ContinueMenu_at4
    lda ContinueMovesThree,x
    bra ContinueMenu_at5
ContinueMenu_at4:
    lda ContinueMovesTwo,x
ContinueMenu_at5:
    sta ContinueChoice
    clc
    adc #$0E
    CALL VecStartScriptSlot0Kind1
    lda #$01
    CALL VecSoundCommand
ContinueMenu_at0:
    ldx ContinueChoice
    lda ContinueCursorRows,x
    sta OBJ_Y+16
    rts
ContinueMenu_at1:
    ldx <zCharacter
    lda ContinueVoices,x
    CALL VecSoundCommand
    lda #$FF
    CALL VecSoundCommand
    inc <zModeDone
ContinueMenu_at2:
    rts

; @original ContinueCursorBlink 75:84A0
; WHAT IT DOES: Every fourth frame, starts the cursor's next blink script (0 to 5 and back, ten steps) in script slot 0.
; HOW: zFrameTick's low two bits; the step in the cursor's life_timer (slot 8) indexes ContinueBlinkScripts;
; StartScriptSlotKind4; the step counted and wrapped at 10.
; Entry: X and Y the caller's. Exit: off frames: A zFrameTick's low bits, N and Z from them, X, Y, C and V kept; else A
; the step, N, Z and C from CMP #$0A, X 0, Y the script, V kept.
ContinueCursorBlink:
.a8
.i8
    lda <zFrameTick
    and #$03
    bne ContinueCursorBlink_at0
    ldy OBJ_WORK_D+8
    lda ContinueBlinkScripts,y
    CLX_KEEP
    CALL VecStartScriptSlotKind4
    inc OBJ_WORK_D+8
    lda OBJ_WORK_D+8
    cmp #$0A
    bcc ContinueCursorBlink_at0
    stz OBJ_WORK_D+8
ContinueCursorBlink_at0:
    rts
