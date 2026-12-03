; The scene overlays' text object, second part: asm/rondo/menu/scene_text_c.s converted for the SA-1 (the copy of scenes $5A, with the
; two scroll shakers; scene_text_c.s holds the copy of scene $58, which the assembler's pointer tables cannot share with this one). The overlay of scenes $58 and $5A
; (the same code twice, at addresses $EE apart: Scene58... at $87AB and Scene5A... at $86BD) shows a line of text from the font:
; an object with five steps (start: clear the line's place and take the line; write: one glyph a frame; show; rise; end),
; the second copy with two scroll shakers, and the scene effects' jump table. Conventions: snes/game/CONVENTIONS.md,
; snes/game/player_input.s's head.
;
; The text's cells are native SNES sprite cells (snes/native/sprites.s: SprTextClear, SprTextPattern, SprTextGlyph; slot = line place * 16 + column), the
; card's font lookup is made at build time (tools/snes/native/sprites.py: each line's glyph images). The decisions stay here: the
; line's number and address, the glyph codes, the waits, the states, the glyph buffer in StageMaskBuffer. A line is its words
; of the table (a pointer to bytes of this file, read through zTemp10): X, then the sprite attribute, then the glyph codes.
; An object's position words are reached by the slot doubled.

.p816
.include "state.inc"
.include "huc.inc"

.export Scene5AQuakeScroll, Scene5AJitterScroll
.export Scene5ATextObject, Scene5ATextStart, Scene5ATextSkipSpace, Scene5ATextPatterns, Scene5ATextWrite
.export Scene5ATextNextGlyph, Scene5ATextLineDone, Scene5ATextReturn, Scene5ATextBlankGlyph
.export Scene5ATextShiftGlyph, Scene5ATextRise, Scene5ATextShow, Scene5ATextEnd

.segment "CODE"
.a8
.i8

; @original Scene5AQuakeScroll 6B:8248
; WHAT IT DOES: A scene object (kind 3): shakes the screen. In state 0 it sets OBJ_WORK_D to $A1 and steps the state on; in
; state 1 it counts it down, shaking the scroll's Y (ScrollY, layer 0) by a random step plus half of $A0 less the count,
; and steps on at zero; after that the shake rides on $50.
; HOW: The random step is VecNextRandom's low nibble into a table of 16 bytes.
; Entry: X the object. Exit: as the last store or increment left them.
Scene5AQuakeScroll:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    lda #$A1
    sta OBJ_WORK_D,x
@at2:
    inc OBJ_STATE,x
    rts
@at0:
    dec a
    bne @at1
    dec OBJ_WORK_D,x
    beq @at2
    lda #$A0
    sec
    sbc OBJ_WORK_D,x
    lsr a
    sta <zTemp00
    CALL VecNextRandom
    and #$0F
    tay
    lda Scene5AQuakeScrollSteps,y
    clc
    adc <zTemp00
    sta ScrollY
    rts
@at1:
    CALL VecNextRandom
    and #$0F
    tay
    lda Scene5AQuakeScrollSteps,y
    clc
    adc #$50
    sta ScrollY
    rts

; @original Scene5AJitterScroll 6B:8287
; WHAT IT DOES: Sets the scroll's Y (layer 0) to a random step of the table.
; HOW: VecNextRandom's low nibble into the table of 16 bytes.
; Entry: nothing. Exit: A the step, Y the index.
Scene5AJitterScroll:
.a8
.i8
    CALL VecNextRandom
    and #$0F
    tay
    lda Scene5AQuakeScrollSteps,y
    sta ScrollY
    rts

; @original Scene5ATextObject 6B:86BD
; WHAT IT DOES: An object handler (kind 1): runs the step of the object's state from the table after it.
; HOW: The state doubled indexes the table; the word through zTemp00 and zTemp01, as the original. The handler's address is one 16-bit copy (A = its high byte and N Z from it reproduced by xba).
; Entry: X the object. Exit: as the step run.
Scene5ATextObject:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda Scene5ATextObjectStates,y
    sta <zTemp00
    sep #$20
    .a8
    xba
    jmp (zTemp00)

; @original Scene5ATextStart 6B:86D9
; WHAT IT DOES: The step for state 0: clears the video memory of the line's place (the place OBJ_START_ARG names: $400
; words of zeros), sets a rising Y speed of -$60, takes the line OBJ_WORK_D names, its sprite attribute from the line's
; second byte, a wait of $12 in OBJ_WORK_H, and steps the state on.
; HOW: The clearing is SprTextClear (snes/native/sprites.s: the place's sixteen SNES cells, slots place * 16 on); ; words, leaves zTemp00 0 as the original's counter); the Y speed is a word reached by the slot doubled; the line pointer is
; the table word, in this file's bank. The line pointer is one 16-bit copy from the table.
; Entry: X the object. Exit: X the object; Y 1; N and Z from the sprite attribute.
Scene5ATextStart:
.a8
.i8
    lda OBJ_START_ARG,x
    CALL SprTextClear           ; the line place's sixteen cells cleared (snes/native/sprites.s: slots place * 16 on)
    stz <zTemp00                ; (the original's clearing loop leaves its counter 0)
    txa
    asl a
    tay
    rep #$20
.a16
    lda #$FFA0
    sta OBJ_VY,y
    sep #$20
.a8
    lda OBJ_WORK_D,x
    asl a
    tay
    rep #$20
    .a16
    lda Scene5ATextLines,y
    sta <zTemp10
    sep #$20
    .a8
    ldy #$01
    lda (<zTemp10),y
    sta OBJ_SPRITE_ATTR,x
    lda #$12
    sta OBJ_WORK_H,x
    inc OBJ_STATE,x
    rts

; @original Scene5ATextSkipSpace 6B:872B
; WHAT IT DOES: A space code: goes on to the next code.
; HOW: One increment.
; Entry: X the object. Exit: as the increment.
Scene5ATextSkipSpace:
.a8
.i8
    inc OBJ_WORK_G,x
    rts

; @original Scene5ATextPatterns 6B:872F
; WHAT IT DOES: The write step for a line whose sprite attribute has bit 7: one pattern of the overlay's own copied from the
; font table (the code, doubled through zTemp00, at $B000 by the code) to the glyph's video place, skipping code $20; at the
; line's end the object is placed and its state stepped on.
; HOW: The pattern copy is SprTextPattern (snes/native/sprites.s): the code's cell, made at build time from the overlay's 64 words at $B000 + code * $80,
; stored into the glyph's SNES cell (slot place * 16 + column); the rest is the original's.
; Entry: X the object, zTemp10-11 the line. Exit: as the last test or jump left them.
Scene5ATextPatterns:
.a8
.i8
    stz <zTemp08
    stz <zBiosAl
    ldy OBJ_WORK_G,x
    iny
    iny
    lda (<zTemp10),y
    cmp #$20
    beq Scene5ATextSkipSpace
    tay                         ; the code: its pattern (the overlay's $B000 + code * $80, made an SNES cell at build time) into the glyph's cell
    lda #$01
    CALL SprTextPattern
    inc OBJ_WORK_G,x
    ldy OBJ_WORK_G,x
    iny
    iny
    lda (<zTemp10),y
    bpl @at1
    jmp Scene5ATextLineDone
@at1:
    rts

; @original Scene5ATextWrite 6B:876B
; WHAT IT DOES: The step for state 1: counts OBJ_WORK_H down, takes the line, and if bit 7 of the sprite attribute is set the
; glyph is drawn from the overlay's patterns instead; otherwise the next code of the line (OBJ_WORK_G) is looked up in the
; card's font into the buffer StageMaskBuffer, or a code $E0.. is the blank glyph, and drawn.
; HOW: The card's font lookup is made at build time (sprites.py text_data: each line's Shift-JIS pairs as glyph images); zBiosAh/Al keep the code; it runs
; into Scene5ATextNextGlyph. The line pointer is one 16-bit copy from the table.
; Entry: X the object. Exit: as the next glyph.
Scene5ATextWrite:
.a8
.i8
    dec OBJ_WORK_H,x
    lda OBJ_WORK_D,x
    asl a
    tay
    rep #$20
    .a16
    lda Scene5ATextLines,y
    sta <zTemp10
    sep #$20
    .a8
    lda OBJ_SPRITE_ATTR,x
    bmi Scene5ATextPatterns
    lda OBJ_WORK_G,x
    inc a
    asl a
    tay
    lda (<zTemp10),y
    sta <zBiosAh
    cmp #$E0
    beq Scene5ATextBlankGlyph
    iny
    lda (<zTemp10),y
    sta <zBiosAl                ; (the card's font lookup is made at build time: the line's glyph images, tools/snes/native/sprites.py text_data)

; @original Scene5ATextNextGlyph 6B:87A6
; WHAT IT DOES: Draws the glyph, goes on to the next code, and if the next code is 0 ends the line.
; HOW: The drawing is SprTextGlyph (snes/native/sprites.s: the build's glyph image for the line and code ORed into its SNES cell); it runs into Scene5ATextLineDone.
; Entry: X the object. Exit: as the last test left it.
Scene5ATextNextGlyph:
.a8
.i8
    lda #$01
    CALL SprTextGlyph           ; the line's glyph image for this code ORed into its cell (snes/native/sprites.s)
    inc OBJ_WORK_G,x
    lda OBJ_WORK_G,x
    inc a
    asl a
    tay
    lda (<zTemp10),y
    bne Scene5ATextReturn

; @original Scene5ATextLineDone 6B:87B6
; WHAT IT DOES: The line is written: the object's X low is the line's first byte, its Y high and the glyph count are cleared and
; the state steps on.
; HOW: The X word is reached by the slot doubled (the slot pushed first); only its low byte is written, as the original.
; Entry: X the object, zTemp10-11 the line. Exit: as the increment.
Scene5ATextLineDone:
.a8
.i8
    lda (<zTemp10)
    phx
    pha
    txa
    asl a
    tax
    pla
    sta OBJ_X,x
    stz OBJ_Y+1,x
    plx
    stz OBJ_WORK_G,x
    inc OBJ_STATE,x

; @original Scene5ATextReturn 6B:87C8
; WHAT IT DOES: Returns.
; Entry, exit: nothing.
Scene5ATextReturn:
.a8
.i8
    rts

; @original Scene5ATextBlankGlyph 6B:87C9
; WHAT IT DOES: A code $E0..: the blank glyph's 32 bytes go to the glyph buffer, then as a drawn glyph.
; HOW: A copy of 32 bytes of this file's table.
; Entry: X the object. Exit: as the next glyph.
Scene5ATextBlankGlyph:
.a8
.i8
    ldy #$00
@at0:
    lda Scene5ATextBlankGlyphBlank,y
    sta StageMaskBuffer,y
    iny
    cpy #$20
    bne @at0
    jmp Scene5ATextNextGlyph

; @original Scene5ATextShiftGlyph 6B:8882
; WHAT IT DOES: Shifts the glyph in the buffer one bit to the right, each 16-bit row.
; HOW: Sixteen rows of LSR and ROR on the buffer's two bytes. Each row's two bytes (the first the high half) are shifted right as one 16-bit value: loaded, the halves swapped (xba), lsr a, swapped back, stored; C of the last cpx and N Z from X as the original leaves them.
; Entry: X the object. Exit: X kept, N and Z from X, C set.
Scene5ATextShiftGlyph:
.a8
.i8
    phx
    ldx #$00
    rep #$20
    .a16
@at0:
    .a16
    lda StageMaskBuffer,x
    xba
    lsr a
    xba
    sta StageMaskBuffer,x
    inx
    inx
    cpx #$20
    bne @at0
    sep #$20
    .a8
    plx
    rts

; @original Scene5ATextRise 6B:88D5
; WHAT IT DOES: The step for state 3: moves the object by its Y speed.
; HOW: ApplyVelocityY and a return.
; Entry: X the object. Exit: as ApplyVelocityY.
Scene5ATextRise:
.a8
.i8
    CALL VecApplyVelocityY
    rts

; @original Scene5ATextShow 6B:88D9
; WHAT IT DOES: The step for state 2: counts OBJ_WORK_H down, then shows the object: the frame and the sprite set the line place
; (OBJ_START_ARG) names, and steps the state on.
; HOW: Two table reads.
; Entry: X the object. Exit: as the last test or increment left them.
Scene5ATextShow:
.a8
.i8
    dec OBJ_WORK_H,x
    bne @at0
    ldy OBJ_START_ARG,x
    lda Scene5ATextShowFrames,y
    sta OBJ_FRAME,x
    lda Scene5ATextShowSpriteSets,y
    sta OBJ_SPRITE_SET,x
    inc OBJ_STATE,x
@at0:
    rts

; @original Scene5ATextEnd 6B:88F1
; WHAT IT DOES: The last step: clears the object.
; HOW: One jump.
; Entry: X the object. Exit: as ClearObject.
Scene5ATextEnd:
.a8
.i8
    JUMP VecClearObject

; @disc load scene 0x5B
; @disc code Scene5ATextObjectStates 6B:86CF 5
; @disc ptrs Scene5ATextLines 6B:88F4 80
; @disc bytes Scene5ATextLineData 6B:8994 1008
; @disc bytes Scene5ATextBlankGlyphBlank 6B:87D8 32
; @disc bytes Scene5ATextShowFrames 6B:8D90 6
; @disc bytes Scene5ATextShowSpriteSets 6B:8D96 6
; @disc bytes Scene5AQuakeScrollSteps 6B:8294 16
