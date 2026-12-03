; The title screen's steps: asm/rondo/menu/title.s converted for the SA-1 (the overlay of scene 4, 6B:8000: scroll in, blinks, wipe,
; logo, palette cycle, the last script, the end). Conventions: snes/game/CONVENTIONS.md, snes/game/player_input.s's head.
;
; The colour chip and the video chip are hardware (hw/title.txt): the palette reads and writes, the colour cycle's chip
; accesses and the tile writes are names this file CALLs and does not define. The decisions stay here: the timers, the sub-mode,
; the sum of the colour cycle and its test, the rotation of the palette in PaletteWork. The scroll words (ScrollX) are
; reached by constant offsets: layer 1's low byte is ScrollX+2, its high byte ScrollX+3.

.p816
.include "state.inc"
.include "huc.inc"

.export TitleScrollIn, TitleBlink, TitleWipe, TitleLogoStart, TitleLogoFade, TitleCycle, TitleLastScript
.export TitleEnd, TitleWait, TitlePaletteRotate, TitleTileRows

.segment "CODE"
.a8
.i8

; @original TitleScrollIn 6B:8084
; WHAT IT DOES: Scrolls the title in from the right, 8 pixels a frame, with the cycling tiles;
; at the end, three blinks to come.
; HOW: TitleTileRows; layer 1's X scroll, its high byte 2; zWaitTimer2 3 and the next sub-mode.
; Entry: nothing. Exit: A the scroll's low byte, N and Z from it, C and V from its subtract; at
; the end, A 3, N and Z from the new sub-mode. X and Y kept.
TitleScrollIn:
    .a8
    .i8
    jsr TitleTileRows
    lda #$02
    sta ScrollX+3
    lda ScrollX+2
    sec
    sbc #$08
    sta ScrollX+2
    bne @at0
    lda #$03
    sta <zWaitTimer2
    inc <zGameSubMode
@at0:
    rts

; @original TitleBlink 6B:809E
; WHAT IT DOES: Every fourth frame, rotates palette 3 from colour 2, counting the blinks down to
; the next sub-mode.
; HOW: Bits 0 and 1 of zFrameTick (the original's TST; A and the flags it keeps are dead for the sub-mode's caller, so the plain
; LDA and BIT); TitlePaletteRotate; zWaitTimer2.
; Entry: nothing. Exit: between, N and V the frame count's bits 7 and 6, Z clear. Otherwise as
; TitlePaletteRotate, with N and Z from the count, or from the new sub-mode.
TitleBlink:
    .a8
    .i8
    lda #$03
    bit <zFrameTick
    bne @at0
    ldx #$32
    jsr TitlePaletteRotate
    dec <zWaitTimer2
    bne @at0
    inc <zGameSubMode
@at0:
    rts

; @original TitleWipe 6B:80AF
; WHAT IT DOES: Moves the raster wipe's line down 2 a frame; past $E0 the effect is off, and on
; reaching 0 a frame's wait and the next sub-mode.
; HOW: zRasterArg; zRasterEffect cleared; zWaitTimer4.
; Entry: nothing. Exit: A the line, N, Z and C from comparing it with $E0; at 0, A 1, N and Z from
; the new sub-mode, C set. V from the add. X and Y kept.
TitleWipe:
    .a8
    .i8
    lda <zRasterArg
    clc
    adc #$02
    sta <zRasterArg
    beq TitleWipeNext
    cmp #$E0
    bcc TitleWipeEnd
    stz <zRasterEffect
    rts
TitleWipeNext:
    lda #$01
    sta <zWaitTimer4
    inc <zGameSubMode
TitleWipeEnd:
    rts

; @original TitleLogoStart 6B:80C6
; WHAT IT DOES: Starts the logo: three waits of 10, script 1 on slot 0, and music $55.
; HOW: zWaitTimer, zWaitTimer2 and zWaitTimer3; StartScriptSlotKind1; SoundCommand.
; WAITS: no.
; Entry: nothing. Exit: as SoundCommand after the script's start, with N and Z from the new
; sub-mode.
TitleLogoStart:
    .a8
    .i8
    lda #$0A
    sta <zWaitTimer
    sta <zWaitTimer2
    sta <zWaitTimer3
    lda #$01
    CALL VecStartScriptSlot0Kind1
    lda #$55
    CALL VecSoundCommand
    inc <zGameSubMode
    rts

; @original TitleLogoFade 6B:80DB
; WHAT IT DOES: The logo's palettes: while zWaitTimer lasts, palette 1 rotates from colour 6;
; while zWaitTimer2 is not negative, palette 2 from colour 6 and three frames' hold; after a hold,
; script 2 on slot 0; then every other frame palette 0 from colour 5, until zWaitTimer3 goes
; negative, a frame's wait and the next sub-mode.
; HOW: TitlePaletteRotate by the waits; zWaitTimer4 the hold.
; Entry: nothing. Exit: as the last of those steps left the registers.
TitleLogoFade:
    .a8
    .i8
    lda <zWaitTimer
    beq @at0
    dec <zWaitTimer
    ldx #$16
    jsr TitlePaletteRotate
@at0:
    lda <zWaitTimer2
    bmi @at1
    ldx #$26
    jsr TitlePaletteRotate
    dec <zWaitTimer2
    lda #$03
    sta <zWaitTimer4
    rts
@at1:
    lda <zWaitTimer4
    beq @at2
    dec <zWaitTimer4
    bne @at3
    lda #$02
    JUMP VecStartScriptSlot0Kind1
@at2:
    lda <zWaitTimer3
    bmi TitleWipeNext
    lda #$01
    bit <zFrameTick
    bne @at3
    dec <zWaitTimer3
    ldx #$05
    jsr TitlePaletteRotate
@at3:
    rts

; @original TitleCycle 6B:8111
; WHAT IT DOES: Every fourth frame, moves colour 0 of palettes 0, 1 and 2 on by $49 together,
; until its low three bits are all set; then zWaitTimer4 $FF and the next sub-mode.
; HOW: zWaitTimer4 counts the frames. The colour part (reads colour 0, one level more in each channel, writes the new colour to colours 0, $10 and $20, and leaves it,
; as an SNES colour, in zTemp00 and 01) is bg_pal's TitleCycleColours; the original added $49 to the nine-bit word and tested its low three bits (blue level 7), here the test is
; the SNES colour's blue channel (bits 10-14 = bits 2-6 of zTemp01) at its top level, 31.
; Entry: nothing. Exit: between, N and Z from the count's low bits, A them. Otherwise A the
; colour's blue bits, N, Z and C from comparing them with their top level; at the end, A $FF, N and Z from the new sub-mode, C set.
; X and Y kept.
TitleCycle:
    .a8
    .i8
    inc <zWaitTimer4
    lda <zWaitTimer4
    and #$03
    bne @at0
    CALL TitleCycleColours
    lda <zTemp01
    and #$7C
    cmp #$7C
    bne @at0
    lda #$FF
    sta <zWaitTimer4
    inc <zGameSubMode
@at0:
    rts

; @original TitleLastScript 6B:8170
; WHAT IT DOES: Starts script 0 on slot 0 as kind 2, with $20 frames to wait.
; HOW: zWaitTimer4; the next sub-mode; StartScriptSlotKind2.
; Entry: nothing. Exit: as StartScriptSlot0Kind2 with script 0: A, X and Y 0, Z set.
TitleLastScript:
    .a8
    .i8
    lda #$20
    sta <zWaitTimer4
    inc <zGameSubMode
    lda #$00
    JUMP VecStartScriptSlot0Kind2

; @original TitleEnd 6B:817A
; WHAT IT DOES: The title's end: marks it seen, so Run skips it next time, and finishes the mode.
; HOW: TitleSeen 1, zModeDone counted up.
; Entry: nothing. Exit: A 1, N and Z from zModeDone. X, Y, C and V kept.
TitleEnd:
    .a8
    .i8
    lda #$01
    sta TitleSeen
    inc <zModeDone
    rts

; @original TitleWait 6B:8182
; WHAT IT DOES: Waits out zWaitTimer4, then the next sub-mode.
; HOW: Counted down a frame.
; Entry: nothing. Exit: N and Z from the timer, or from the new sub-mode. A, X, Y, C, V kept.
TitleWait:
    .a8
    .i8
    dec <zWaitTimer4
    bne @at0
    inc <zGameSubMode
@at0:
    rts

; @original TitlePaletteRotate 6B:8189
; WHAT IT DOES: Rotates part of a 16-colour palette by one: from the colour given to the last,
; each takes the next one's place and the first goes to the end.
; HOW: The palette's 16 SNES colours read into PaletteWork (ColourReadPaletteWork, A the palette's first colour number), the first colour kept in PaletteWorkSpare, the rest moved down, then the 32 bytes written back (ColourWritePaletteWork, A the same number, kept on the stack meanwhile). 16-bit: each colour is a word, kept and moved by word copies (the loop is the original's; the CPX leaves C as the original).
; Entry: X the palette in its high nibble, the first colour in its low. Exit: A the palette's first colour number, X $22, Y kept.
TitlePaletteRotate:
    .a8
    .i8
    txa
    and #$F0
    pha
    CALL ColourReadPaletteWork
    txa
    and #$0F
    asl a
    tax
    rep #$20
    .a16
    lda PaletteWork,x
    sta PaletteWorkSpare        ; the first colour (a word) kept
@at0:
    lda PaletteWork+2,x
    sta PaletteWork,x           ; each colour takes the next one's place: a word copy
    inx
    inx
    cpx #$22
    bcc @at0
    sep #$20
    .a8
    pla
    CALL ColourWritePaletteWork
    rts

; @original TitleTileRows 6B:81CA
; WHAT IT DOES: Writes the title's two rows of cycling tiles, $96 on by the frame count's bits 1
; and 2: two tiles at VRAM $0060, two at $00E0.
; HOW: The first tile is worked out here (zTemp00); the video writes (the two addresses, four tile words each the tile and $31,
; the tile counted on after each: the original's SelectVramWriteAddress, SelectVramData and TitleTileWrite) are
; TitleTileRowsHw, which leaves zTemp00 four on.
; Entry: nothing. Exit: zTemp00 the first tile plus 4. X and Y kept.
TitleTileRows:
    .a8
    .i8
    lda <zFrameTick
    asl a
    and #$0C
    clc
    adc #$96
    sta <zTemp00
    CALL TitleTileRowsHw
    rts
