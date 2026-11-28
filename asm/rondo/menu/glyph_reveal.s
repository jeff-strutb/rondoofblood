; @routine 00DD:000 GlyphObjectByState
; @run 6F:A000
; WHAT IT DOES: Goes to the handler of the object's state.
; HOW: The state doubled indexes a table of addresses; the address goes to zTemp00 and zTemp01 and
; is jumped through.
; WAITS: no.
; Entry: X the object. Exit: as the handler chosen, entered with A the address's high byte, Y the
; state doubled and C its bit 7 before.
GlyphObjectStates = $A012 ; a handler by state
GlyphObjectFrames = $A226 ; the glide's frame by start argument
GlyphObjectSets = $A22B ; the glide's sprite set by start argument
GlyphStrings = $A230 ; a string by work_d
GlyphObjectByState:
    lda a:OBJ_STATE,x
    asl a
    tay
    lda a:GlyphObjectStates,y
    sta z:zTemp00
    lda a:GlyphObjectStates+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 00DD:049 GlyphRevealNext
; @run 6F:A049
; WHAT IT DOES: Draws the next glyph of the object's string over what is in VRAM. After the last
; one it places the object, gives it its gliding frame and sprite set, starts the glide's count at
; 16 and goes on a state; object $2E also starts script slot 7 as kind 3 with script 1.
; HOW: work_d picks the string, work_g counts the glyphs. The glyph's 12-dot font comes from
; ex_getfnt into the buffer at $3B44, the 4 bytes before and after it cleared; for an odd count it
; is shifted right 4 dots; GlyphPassByStep draws it.
; WAITS: no.
; Entry: X the object. Exit: X kept, V as GlyphPassByStep's. With glyphs left: A the next code's
; high byte, N and Z from it, Y twice the count plus one, C bit 7 of the count. At the end: N and Z
; from the new state, C from comparing the object with $2E; A $10 and Y the start argument, or for
; object $2E A and Y 1.
GlyphRevealNext:
    lda a:OBJ_WORK_D,x
    asl a
    tay
    lda a:GlyphStrings,y
    sta z:zTemp10
    lda a:GlyphStrings+1,y
    sta z:zTemp11
    lda a:OBJ_WORK_G,x
    asl a
    inc a
    tay
    lda (zTemp10),y
    sta z:zBiosAh
    iny
    lda (zTemp10),y
    sta z:zBiosAl
    lda #$44
    sta z:zBiosBl
    lda #$3B
    sta z:zBiosBh
    lda #$01
    sta z:zBiosDh
    phx
    jsr BiosExGetfnt
    plx
    stz a:StageMaskBuffer
    stz a:StageMaskBuffer+1
    stz a:StageMaskBuffer+2
    stz a:StageMaskBuffer+3
    stz a:StageMaskBuffer+28
    stz a:StageMaskBuffer+29
    stz a:StageMaskBuffer+30
    stz a:StageMaskBuffer+31
    lda a:OBJ_WORK_G,x
    lsr a
    bcc GlyphRevealNext_at0
    jsr ShiftGlyphBufferRight
    jsr ShiftGlyphBufferRight
    jsr ShiftGlyphBufferRight
    jsr ShiftGlyphBufferRight
GlyphRevealNext_at0:
    jsr GlyphPassByStep
    inc a:OBJ_WORK_G,x
    lda a:OBJ_WORK_G,x
    asl a
    inc a
    tay
    lda (zTemp10),y
    bne GlyphRevealNext_at2
    lda (zTemp10)
    sta a:OBJ_X_LO,x
    ldy a:OBJ_START_ARG,x
    lda a:GlyphObjectFrames,y
    sta a:OBJ_FRAME,x
    lda a:GlyphObjectSets,y
    sta a:OBJ_SPRITE_SET,x
    lda #$10
    sta a:OBJ_WORK_G,x
    cpx #$2E
    bne GlyphRevealNext_at1
    phx
    lda #$01
    ldx #$07
    jsr VecStartScriptSlotKind3
    plx
GlyphRevealNext_at1:
    inc a:OBJ_STATE,x
GlyphRevealNext_at2:
    rts
