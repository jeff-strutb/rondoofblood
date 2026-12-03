; The glyph reveal's object dispatch and its string drawing: asm/rondo/menu/glyph_reveal.s converted for the SA-1 (the copy of the kernel's
; start, at 6F:A000). Conventions: snes/game/CONVENTIONS.md and snes/game/player_input.s's head. The font fetch is the System Card's
; BiosExGetfnt (hardware: snes/game/hw/glyph_reveal.txt); its arguments, the original's zBiosAh/Al, Bl/Bh, Dh bytes, go in A, Y and X.

.p816
.include "state.inc"

.export GlyphObjectByState, GlyphRevealNext

.segment "CODE"
.a8
.i8

; @disc load scene
; @disc code GlyphObjectStates 6F:A012 5
; @disc bytes GlyphObjectFrames 6F:A226 5
; @disc bytes GlyphObjectSets 6F:A22B 5
; @disc ptrs GlyphStrings 6F:A230 29
; @disc bytes GlyphStringData 6F:A26A 662


; @original GlyphObjectByState 6F:A000
; WHAT IT DOES: Goes to the handler of the object's state.
; HOW: The handler word of the table (native addresses, NEAR_ stubs for other files' routines) goes to zTemp00/01 and is jumped through.
; 16-bit: zTemp00 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X the object. Exit: as the handler chosen, entered with A the address's high byte, Y the
; state doubled and C its bit 7 before.
GlyphObjectByState:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda GlyphObjectStates,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)


; @original GlyphRevealNext 6F:A049
; WHAT IT DOES: Draws the next glyph of the object's string over what is in VRAM. After the last
; one it places the object, gives it its gliding frame and sprite set, starts the glide's count at
; 16 and goes on a state; object $2E also starts script slot 7 as kind 3 with script 1.
; HOW: The string through zTemp10/11 as the original; BiosExGetfnt is called with A the code's high byte, Y its low byte and X 4, the buffer's offset the dots go to (StageMaskBuffer+4, the original's $3B44), the object kept on the stack; the object's X low byte is stored through Y doubled.
; 16-bit: zTemp10 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X the object. Exit: X kept, V as GlyphPassByStep's. With glyphs left: A the next code's
; high byte, N and Z from it, Y twice the count plus one, C bit 7 of the count. At the end: N and Z
; from the new state, C from comparing the object with $2E; A $10 and Y the start argument, or for
; object $2E A and Y 1.
GlyphRevealNext:
.a8
.i8
    lda OBJ_WORK_D,x
    asl a
    tay
    rep #$20
.a16
    lda GlyphStrings,y
    sta <zTemp10
    sep #$20
.a8
    lda OBJ_WORK_G,x
    asl a
    inc a
    tay
    lda (<zTemp10),y
    pha                         ; the code's high byte (the original's zBiosAh)
    iny
    lda (<zTemp10),y
    tay                         ; its low byte (zBiosAl)
    pla
    phx
    ldx #$04                    ; the buffer's offset: the original's $3B44
    CALL BiosExGetfnt
    plx
    stz StageMaskBuffer
    stz StageMaskBuffer+1
    stz StageMaskBuffer+2
    stz StageMaskBuffer+3
    stz StageMaskBuffer+28
    stz StageMaskBuffer+29
    stz StageMaskBuffer+30
    stz StageMaskBuffer+31
    lda OBJ_WORK_G,x
    lsr a
    bcc @at0
    CALL ShiftGlyphBufferRight
    CALL ShiftGlyphBufferRight
    CALL ShiftGlyphBufferRight
    CALL ShiftGlyphBufferRight
@at0:
    CALL GlyphPassByStep
    inc OBJ_WORK_G,x
    lda OBJ_WORK_G,x
    asl a
    inc a
    tay
    lda (<zTemp10),y
    bne @at2
    lda (<zTemp10)
    phx                         ; the object's X low byte, by the slot doubled
    pha
    txa
    asl a
    tax
    pla
    sta OBJ_X,x
    plx
    ldy OBJ_START_ARG,x
    lda GlyphObjectFrames,y
    sta OBJ_FRAME,x
    lda GlyphObjectSets,y
    sta OBJ_SPRITE_SET,x
    lda #$10
    sta OBJ_WORK_G,x
    cpx #$2E
    bne @at1
    phx
    lda #$01
    ldx #$07
    CALL VecStartScriptSlotKind3
    plx
@at1:
    inc OBJ_STATE,x
@at2:
    rts
