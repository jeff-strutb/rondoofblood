; The scene overlays' text object: asm/rondo/menu/scene_text_c.s converted for the SA-1. The overlay of scenes $58 and $5A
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

.export SceneEffectsVecStep
.export Scene58TextObject, Scene58TextStart, Scene58TextSkipSpace, Scene58TextPatterns, Scene58TextWrite
.export Scene58TextNextGlyph, Scene58TextLineDone, Scene58TextReturn, Scene58TextBlankGlyph
.export Scene58TextShiftGlyph, Scene58TextRise, Scene58TextShow, Scene58TextEnd
.import RunScriptSlotsByPause

.segment "CODE"
.a8
.i8

; @original SceneEffectsVecStep 6C:8003
; WHAT IT DOES: The second entry of the jump table at the start of the scene overlay: goes to the script slots'
; step at $829F (RunScriptSlotsByPause, pending: another batch's).
; HOW: One jump.
; Entry: X as the caller set it. Exit: as the routine jumped to.
SceneEffectsVecStep:
    .a8
    .i8
    JUMP RunScriptSlotsByPause

; @original Scene58TextObject 6B:87AB
; WHAT IT DOES: An object handler (kind 1): runs the step of the object's state from the table after it.
; HOW: The state doubled indexes the table; the word through zTemp00 and zTemp01, as the original. 16-bit runs (rep #$20 / sep #$20): zTemp00.
; Entry: X the object. Exit: as the step run.
Scene58TextObject:
    .a8
    .i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda Scene58TextObjectStates,y
    sta <zTemp00
    sep #$20
    .a8
    xba                         ; A the high byte, N and Z from it, as the original left them
    jmp (zTemp00)

; @original Scene58TextStart 6B:87C7
; WHAT IT DOES: The step for state 0: clears the video memory of the line's place (the place OBJ_START_ARG names: $400
; words of zeros), sets a rising Y speed of -$60, takes the line OBJ_WORK_D names, its sprite attribute from the line's
; second byte, a wait of $12 in OBJ_WORK_H, and steps the state on.
; HOW: The clearing is SprTextClear (snes/native/sprites.s: the place's sixteen SNES cells, slots place * 16 on); ; words, leaves zTemp00 0 as the original's counter); the Y speed is a word reached by the slot doubled; the line pointer is
; the table word, in this file's bank.
; Entry: X the object. Exit: X the object; Y 1; N and Z from the sprite attribute.
Scene58TextStart:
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
    lda Scene58TextLines,y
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

; @original Scene58TextSkipSpace 6B:8819
; WHAT IT DOES: A space code: goes on to the next code.
; HOW: One increment.
; Entry: X the object. Exit: as the increment.
Scene58TextSkipSpace:
    .a8
    .i8
    inc OBJ_WORK_G,x
    rts

; @original Scene58TextPatterns 6B:881D
; WHAT IT DOES: The write step for a line whose sprite attribute has bit 7: one pattern of the overlay's own copied from the
; font table (the code, doubled through zTemp00, at $B000 by the code) to the glyph's video place, skipping code $20; at the
; line's end the object is placed and its state stepped on.
; HOW: The pattern copy is SprTextPattern (snes/native/sprites.s): the code's cell, made at build time from the overlay's 64 words at $B000 + code * $80,
; stored into the glyph's SNES cell (slot place * 16 + column); the rest is the original's.
; Entry: X the object, zTemp10-11 the line. Exit: as the last test or jump left them.
Scene58TextPatterns:
    .a8
    .i8
    stz <zTemp08
    stz <zBiosAl
    ldy OBJ_WORK_G,x
    iny
    iny
    lda (<zTemp10),y
    cmp #$20
    beq Scene58TextSkipSpace
    tay                         ; the code: its pattern (the overlay's $B000 + code * $80, made an SNES cell at build time) into the glyph's cell
    lda #$00
    CALL SprTextPattern
    inc OBJ_WORK_G,x
    ldy OBJ_WORK_G,x
    iny
    iny
    lda (<zTemp10),y
    bpl @at1
    jmp Scene58TextLineDone
@at1:
    rts

; @original Scene58TextWrite 6B:8859
; WHAT IT DOES: The step for state 1: counts OBJ_WORK_H down, takes the line, and if bit 7 of the sprite attribute is set the
; glyph is drawn from the overlay's patterns instead; otherwise the next code of the line (OBJ_WORK_G) is looked up in the
; card's font into the buffer StageMaskBuffer, or a code $E0.. is the blank glyph, and drawn.
; HOW: The card's font lookup is made at build time (sprites.py text_data: each line's Shift-JIS pairs as glyph images); zBiosAh/Al keep the code; it runs 16-bit runs (rep #$20 / sep #$20): zTemp10.
; into Scene58TextNextGlyph.
; Entry: X the object. Exit: as the next glyph.
Scene58TextWrite:
    .a8
    .i8
    dec OBJ_WORK_H,x
    lda OBJ_WORK_D,x
    asl a
    tay
    rep #$20
    .a16
    lda Scene58TextLines,y
    sta <zTemp10
    sep #$20
    .a8
    lda OBJ_SPRITE_ATTR,x
    bmi Scene58TextPatterns
    lda OBJ_WORK_G,x
    inc a
    asl a
    tay
    lda (<zTemp10),y
    sta <zBiosAh
    cmp #$E0
    beq Scene58TextBlankGlyph
    iny
    lda (<zTemp10),y
    sta <zBiosAl                ; (the card's font lookup is made at build time: the line's glyph images, tools/snes/native/sprites.py text_data)

; @original Scene58TextNextGlyph 6B:8894
; WHAT IT DOES: Draws the glyph, goes on to the next code, and if the next code is 0 ends the line.
; HOW: The drawing is SprTextGlyph (snes/native/sprites.s: the build's glyph image for the line and code ORed into its SNES cell); it runs into Scene58TextLineDone.
; Entry: X the object. Exit: as the last test left it.
Scene58TextNextGlyph:
    .a8
    .i8
    lda #$00
    CALL SprTextGlyph           ; the line's glyph image for this code ORed into its cell (snes/native/sprites.s)
    inc OBJ_WORK_G,x
    lda OBJ_WORK_G,x
    inc a
    asl a
    tay
    lda (<zTemp10),y
    bne Scene58TextReturn

; @original Scene58TextLineDone 6B:88A4
; WHAT IT DOES: The line is written: the object's X low is the line's first byte, its Y high and the glyph count are cleared and
; the state steps on.
; HOW: The X word is reached by the slot doubled (the slot pushed first); only its low byte is written, as the original.
; Entry: X the object, zTemp10-11 the line. Exit: as the increment.
Scene58TextLineDone:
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

; @original Scene58TextReturn 6B:88B6
; WHAT IT DOES: Returns.
; Entry, exit: nothing.
Scene58TextReturn:
    .a8
    .i8
    rts

; @original Scene58TextBlankGlyph 6B:88B7
; WHAT IT DOES: A code $E0..: the blank glyph's 32 bytes go to the glyph buffer, then as a drawn glyph.
; HOW: A copy of 32 bytes of this file's table.
; Entry: X the object. Exit: as the next glyph.
Scene58TextBlankGlyph:
    .a8
    .i8
    ldy #$00
@at0:
    lda Scene58TextBlankGlyphBlank,y
    sta StageMaskBuffer,y
    iny
    cpy #$20
    bne @at0
    jmp Scene58TextNextGlyph

; @original Scene58TextShiftGlyph 6B:8970
; WHAT IT DOES: Shifts the glyph in the buffer one bit to the right, each 16-bit row.
; HOW: Sixteen rows of LSR and ROR on the buffer's two bytes.
; Entry: X the object. Exit: X kept, N and Z from X, C set.
Scene58TextShiftGlyph:
    .a8
    .i8
    phx
    ldx #$00
@at0:
    lsr StageMaskBuffer,x
    ror StageMaskBuffer+1,x
    inx
    inx
    cpx #$20
    bne @at0
    plx
    rts

; @original Scene58TextRise 6B:89C3
; WHAT IT DOES: The step for state 3: moves the object by its Y speed.
; HOW: ApplyVelocityY and a return.
; Entry: X the object. Exit: as ApplyVelocityY.
Scene58TextRise:
    .a8
    .i8
    CALL VecApplyVelocityY
    rts

; @original Scene58TextShow 6B:89C7
; WHAT IT DOES: The step for state 2: counts OBJ_WORK_H down, then shows the object: the frame and the sprite set the line place
; (OBJ_START_ARG) names, and steps the state on.
; HOW: Two table reads.
; Entry: X the object. Exit: as the last test or increment left them.
Scene58TextShow:
    .a8
    .i8
    dec OBJ_WORK_H,x
    bne @at0
    ldy OBJ_START_ARG,x
    lda Scene58TextShowFrames,y
    sta OBJ_FRAME,x
    lda Scene58TextShowSpriteSets,y
    sta OBJ_SPRITE_SET,x
    inc OBJ_STATE,x
@at0:
    rts

; @original Scene58TextEnd 6B:89DF
; WHAT IT DOES: The last step: clears the object.
; HOW: One jump.
; Entry: X the object. Exit: as ClearObject.
Scene58TextEnd:
    .a8
    .i8
    JUMP VecClearObject

; @disc load scene 0x59
; @disc code Scene58TextObjectStates 6B:87BD 5
; @disc ptrs Scene58TextLines 6B:89E2 80
; @disc bytes Scene58TextLineData 6B:8A82 1008
; @disc bytes Scene58TextBlankGlyphBlank 6B:88C6 32
; @disc bytes Scene58TextShowFrames 6B:8E7E 6
; @disc bytes Scene58TextShowSpriteSets 6B:8E84 6

