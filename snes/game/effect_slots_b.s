; The palette effects kind 2 (fade) and kind 3 (colour) of the stage overlays and two scenes' overlays: asm/rondo/menu/effect_slots_b.s
; converted for the SA-1. Each of the 28 routines is one overlay's copy (named by the disc sector the overlay is read from) of
; EffectFade1A31 or EffectColour1A31: the same body, the tables of the overlay.
;
; Conventions: snes/game/CONVENTIONS.md. Colours are SNES BGR555 words (the lists' colours are made at build time from the disc's nine-bit colours,
; tools/snes/logic/colourconv.py) and the routines call bg_pal's native colour routines (snes/engine/COLOUR_NATIVE.md); a colour is named by its number in
; the game's palette set (zTemp08 low, zTemp09 high; the build's place maps say which CGRAM entries that is):
;   ColourReadPalette   the 16 colours of the palette whose first colour number is in zTemp08/zTemp09, as SNES words, into SavedColoursLo (32 bytes)
;   ColourWritePalette  SavedColoursLo's 16 colours back to that palette
;   ColourFadeBuffer    SavedColoursLo's colours one step down
;   ColourSet           one colour: the number in zTemp08/zTemp09, the SNES colour in zTemp0A (low) and zTemp0B (high)
; Each keeps A, X, Y.
;
; The tables. The original reads an overlay's lists from the overlay's memory: through the words at $9402 (kind 2) and $9406
; (kind 3) for a list number below $80, and through a table at an address its own code holds for a list number from $80 up.
; Here each is a table of this file read from the disc image the overlay is loaded in (the `load scene` line above each group;
; the scenes are those Memory.stage loads for the stage that reads the overlay, scene 91 for sector 2707):
;   - $9402 and $9406 hold $9438 in all 14 stage images (and $9414/$9410 in sector 2707's): the stage's kind-3 lists are the
;     shared block at $9438, EffectColourSharedLists; the kind-2 pointer of a stage image points at the same bytes, which are
;     colours, not pointers, so a stage's kind 2 has no list below $80 that works; the path is kept and reads those bytes as the
;     original does (EffectColourSharedLists).
;   - the table a negative list number picks: kind 3, raw bytes (4 a list number: 260 bytes reach every list number); kind 2, words
;     that point to lists. Only sectors 0251 and 2707 hold a real table of kind 2 (the words point to lists of a timer, address
;     words and $FF): its words are written by the build as native addresses and its lists are tables of this file. In the other
;     twelve overlays the address the code holds is inside the overlay's own kind 1 lists, which a negative kind 2 list number
;     never picks as a table: the 256 bytes are kept as words, read as the original reads them. Nothing in the disc
;     shows those paths taken: the bytes at those addresses are not tables of kind 2 (reported in the batch's report).

.p816
.include "state.inc"

.export EffectColour05C1
.export EffectFade0721
.export EffectColour0721
.export EffectFade0881
.export EffectColour0881
.export EffectFade0B41
.export EffectColour0B41
.export EffectFade0EB1
.export EffectColour0EB1
.export EffectFade10C1
.export EffectColour10C1
.export EffectFade12D1
.export EffectColour12D1
.export EffectFade1611
.export EffectColour1611
.export EffectFade16C1
.export EffectColour16C1
.export EffectFade0251
.export EffectFade0511
.export EffectFade07D1
.export EffectFade0931
.export EffectFade0BF1
.export EffectFade2707
.export EffectColour0251
.export EffectColour0511
.export EffectColour07D1
.export EffectColour0931
.export EffectColour0BF1

.segment "CODE"
.a8
.i8

; @original EffectColour05C1 6C:84FF
; WHAT IT DOES: Kind 3 of the palette effects; as EffectColour1A31 with this overlay's table of lists for a
; negative list number ($89E5), Secret stage 02's overlay.
; HOW: The original's body. The four stores to the colour chip are ColourSet (number zTemp08/09, SNES colour zTemp0A/0B); the list
; pointer of a list number below $80 is EffectColourSharedLists, from $80 up EffectColour05C1Lists.
; Entry: X the slot. Exit: the slot given back (ClearEffectSlot1A31): A the colour's high byte, Y 3, N and Z from A, X kept. Clobbers zTemp00-01, zTemp08-0B.
EffectColour05C1:
.a8
.i8
    lda ScriptSlotScript,x
    bmi @at0
    asl a
    asl a
    adc #<EffectColourSharedLists   ; the overlay's pointer at $9406, here the table's address
    sta <zTemp00
    lda #$00
    adc #>EffectColourSharedLists
    sta <zTemp01
    bra @at1
@at0:
    asl a
    asl a
    adc #<EffectColour05C1Lists
    sta <zTemp00
    lda #$00
    adc #>EffectColour05C1Lists
    sta <zTemp01
@at1:
    ldy #$00
    lda (<zTemp00),y
    sta <zTemp08
    iny
    lda (<zTemp00),y
    sta <zTemp09
    iny
    lda (<zTemp00),y
    sta <zTemp0A
    iny
    lda (<zTemp00),y
    sta <zTemp0B
    CALL ColourSet                 ; zTemp08/09 the colour's number, zTemp0A/0B the SNES colour
    JUMP ClearEffectSlot1A31

; @original EffectFade0721 6C:8362
; WHAT IT DOES: Kind 2 of the palette effects: fades palettes down a step a round; as EffectFade1A31 with this
; overlay's table of lists for a negative list number ($89E7), Secret stage 03's overlay.
; HOW: The original's body. The palette is read and written back by ColourReadPalette and ColourWritePalette (zTemp08/09 the colour number) and the step down of the
; colours of SavedColoursLo is ColourFadeBuffer (the original's per-field loop, on SNES words).
; The list pointer of a list number below $80 is the address of EffectColourSharedLists; for $80 and up EffectFade0721Lists.
; Entry: X the slot. Exit: while waiting, A the timer, N and Z from its new value; at a list's end A $FF, Z and C set, X $20 when a
; palette was changed (else the slot), Y the list's place, V from the last subtract run (else kept). Clobbers zTemp00-02, zTemp08-09, zBiosAl-Ah.
EffectFade0721:
.a8
.i8
    lda ScriptSlotTimer,x
    beq @at0
    dec ScriptSlotTimer,x
    rts
@at0:
    inc ScriptSlotField24,x
    lda ScriptSlotField24,x
    cmp #$08
    bcc @at1
    JUMP ClearEffectSlot1A31
@at1:
    lda ScriptSlotScript,x
    asl a
    tay
    bcc @at2
    lda EffectFade0721Lists,y
    sta <zTemp00
    lda EffectFade0721Lists+1,y
    sta <zTemp01
    bra @at3
@at2:
    lda #<EffectColourSharedLists              ; the overlay's pointer at $9402, here the table's address
    sta <zBiosAl
    lda #>EffectColourSharedLists
    sta <zBiosAh
    lda (<zBiosAl),y
    sta <zTemp00
    iny
    lda (<zBiosAl),y
    sta <zTemp01
@at3:
    ldy #$00
    lda (<zTemp00),y
    sta ScriptSlotTimer,x
    iny
@at9:
    lda (<zTemp00),y
    cmp #$FF
    bne @at4
    rts
@at4:
    sta <zTemp08
    iny
    lda (<zTemp00),y
    sta <zTemp09
    iny
    CALL ColourReadPalette      ; the palette at zTemp08/09: its 16 colours, SNES words, into SavedColoursLo
    CALL ColourFadeBuffer       ; each one step down (the SNES levels of the game's levels one lower)
    ldx #$20                    ; the original's loop leaves X $20
    CALL ColourWritePalette     ; and back
    jmp @at9

; @original EffectColour0721 6C:84FF
; WHAT IT DOES: Kind 3 of the palette effects; as EffectColour1A31 with this overlay's table of lists for a
; negative list number ($89E7), Secret stage 03's overlay.
; HOW: The original's body. The four stores to the colour chip are ColourSet (number zTemp08/09, SNES colour zTemp0A/0B); the list
; pointer of a list number below $80 is EffectColourSharedLists, from $80 up EffectColour0721Lists.
; Entry: X the slot. Exit: the slot given back (ClearEffectSlot1A31): A the colour's high byte, Y 3, N and Z from A, X kept. Clobbers zTemp00-01, zTemp08-0B.
EffectColour0721:
.a8
.i8
    lda ScriptSlotScript,x
    bmi @at0
    asl a
    asl a
    adc #<EffectColourSharedLists   ; the overlay's pointer at $9406, here the table's address
    sta <zTemp00
    lda #$00
    adc #>EffectColourSharedLists
    sta <zTemp01
    bra @at1
@at0:
    asl a
    asl a
    adc #<EffectColour0721Lists
    sta <zTemp00
    lda #$00
    adc #>EffectColour0721Lists
    sta <zTemp01
@at1:
    ldy #$00
    lda (<zTemp00),y
    sta <zTemp08
    iny
    lda (<zTemp00),y
    sta <zTemp09
    iny
    lda (<zTemp00),y
    sta <zTemp0A
    iny
    lda (<zTemp00),y
    sta <zTemp0B
    CALL ColourSet                 ; zTemp08/09 the colour's number, zTemp0A/0B the SNES colour
    JUMP ClearEffectSlot1A31

; @original EffectFade0881 6C:8362
; WHAT IT DOES: Kind 2 of the palette effects: fades palettes down a step a round; as EffectFade1A31 with this
; overlay's table of lists for a negative list number ($89E9), Secret stage 04's overlay.
; HOW: The original's body. The palette is read and written back by ColourReadPalette and ColourWritePalette (zTemp08/09 the colour number) and the step down of the
; colours of SavedColoursLo is ColourFadeBuffer (the original's per-field loop, on SNES words).
; The list pointer of a list number below $80 is the address of EffectColourSharedLists; for $80 and up EffectFade0881Lists.
; Entry: X the slot. Exit: while waiting, A the timer, N and Z from its new value; at a list's end A $FF, Z and C set, X $20 when a
; palette was changed (else the slot), Y the list's place, V from the last subtract run (else kept). Clobbers zTemp00-02, zTemp08-09, zBiosAl-Ah.
EffectFade0881:
.a8
.i8
    lda ScriptSlotTimer,x
    beq @at0
    dec ScriptSlotTimer,x
    rts
@at0:
    inc ScriptSlotField24,x
    lda ScriptSlotField24,x
    cmp #$08
    bcc @at1
    JUMP ClearEffectSlot1A31
@at1:
    lda ScriptSlotScript,x
    asl a
    tay
    bcc @at2
    lda EffectFade0881Lists,y
    sta <zTemp00
    lda EffectFade0881Lists+1,y
    sta <zTemp01
    bra @at3
@at2:
    lda #<EffectColourSharedLists              ; the overlay's pointer at $9402, here the table's address
    sta <zBiosAl
    lda #>EffectColourSharedLists
    sta <zBiosAh
    lda (<zBiosAl),y
    sta <zTemp00
    iny
    lda (<zBiosAl),y
    sta <zTemp01
@at3:
    ldy #$00
    lda (<zTemp00),y
    sta ScriptSlotTimer,x
    iny
@at9:
    lda (<zTemp00),y
    cmp #$FF
    bne @at4
    rts
@at4:
    sta <zTemp08
    iny
    lda (<zTemp00),y
    sta <zTemp09
    iny
    CALL ColourReadPalette      ; the palette at zTemp08/09: its 16 colours, SNES words, into SavedColoursLo
    CALL ColourFadeBuffer       ; each one step down (the SNES levels of the game's levels one lower)
    ldx #$20                    ; the original's loop leaves X $20
    CALL ColourWritePalette     ; and back
    jmp @at9

; @original EffectColour0881 6C:84FF
; WHAT IT DOES: Kind 3 of the palette effects; as EffectColour1A31 with this overlay's table of lists for a
; negative list number ($89E9), Secret stage 04's overlay.
; HOW: The original's body. The four stores to the colour chip are ColourSet (number zTemp08/09, SNES colour zTemp0A/0B); the list
; pointer of a list number below $80 is EffectColourSharedLists, from $80 up EffectColour0881Lists.
; Entry: X the slot. Exit: the slot given back (ClearEffectSlot1A31): A the colour's high byte, Y 3, N and Z from A, X kept. Clobbers zTemp00-01, zTemp08-0B.
EffectColour0881:
.a8
.i8
    lda ScriptSlotScript,x
    bmi @at0
    asl a
    asl a
    adc #<EffectColourSharedLists   ; the overlay's pointer at $9406, here the table's address
    sta <zTemp00
    lda #$00
    adc #>EffectColourSharedLists
    sta <zTemp01
    bra @at1
@at0:
    asl a
    asl a
    adc #<EffectColour0881Lists
    sta <zTemp00
    lda #$00
    adc #>EffectColour0881Lists
    sta <zTemp01
@at1:
    ldy #$00
    lda (<zTemp00),y
    sta <zTemp08
    iny
    lda (<zTemp00),y
    sta <zTemp09
    iny
    lda (<zTemp00),y
    sta <zTemp0A
    iny
    lda (<zTemp00),y
    sta <zTemp0B
    CALL ColourSet                 ; zTemp08/09 the colour's number, zTemp0A/0B the SNES colour
    JUMP ClearEffectSlot1A31

; @original EffectFade0B41 6C:8362
; WHAT IT DOES: Kind 2 of the palette effects: fades palettes down a step a round; as EffectFade1A31 with this
; overlay's table of lists for a negative list number ($8A01), Secret stage 06's overlay.
; HOW: The original's body. The palette is read and written back by ColourReadPalette and ColourWritePalette (zTemp08/09 the colour number) and the step down of the
; colours of SavedColoursLo is ColourFadeBuffer (the original's per-field loop, on SNES words).
; The list pointer of a list number below $80 is the address of EffectColourSharedLists; for $80 and up EffectFade0B41Lists.
; Entry: X the slot. Exit: while waiting, A the timer, N and Z from its new value; at a list's end A $FF, Z and C set, X $20 when a
; palette was changed (else the slot), Y the list's place, V from the last subtract run (else kept). Clobbers zTemp00-02, zTemp08-09, zBiosAl-Ah.
EffectFade0B41:
.a8
.i8
    lda ScriptSlotTimer,x
    beq @at0
    dec ScriptSlotTimer,x
    rts
@at0:
    inc ScriptSlotField24,x
    lda ScriptSlotField24,x
    cmp #$08
    bcc @at1
    JUMP ClearEffectSlot1A31
@at1:
    lda ScriptSlotScript,x
    asl a
    tay
    bcc @at2
    lda EffectFade0B41Lists,y
    sta <zTemp00
    lda EffectFade0B41Lists+1,y
    sta <zTemp01
    bra @at3
@at2:
    lda #<EffectColourSharedLists              ; the overlay's pointer at $9402, here the table's address
    sta <zBiosAl
    lda #>EffectColourSharedLists
    sta <zBiosAh
    lda (<zBiosAl),y
    sta <zTemp00
    iny
    lda (<zBiosAl),y
    sta <zTemp01
@at3:
    ldy #$00
    lda (<zTemp00),y
    sta ScriptSlotTimer,x
    iny
@at9:
    lda (<zTemp00),y
    cmp #$FF
    bne @at4
    rts
@at4:
    sta <zTemp08
    iny
    lda (<zTemp00),y
    sta <zTemp09
    iny
    CALL ColourReadPalette      ; the palette at zTemp08/09: its 16 colours, SNES words, into SavedColoursLo
    CALL ColourFadeBuffer       ; each one step down (the SNES levels of the game's levels one lower)
    ldx #$20                    ; the original's loop leaves X $20
    CALL ColourWritePalette     ; and back
    jmp @at9

; @original EffectColour0B41 6C:84FF
; WHAT IT DOES: Kind 3 of the palette effects; as EffectColour1A31 with this overlay's table of lists for a
; negative list number ($8A01), Secret stage 06's overlay.
; HOW: The original's body. The four stores to the colour chip are ColourSet (number zTemp08/09, SNES colour zTemp0A/0B); the list
; pointer of a list number below $80 is EffectColourSharedLists, from $80 up EffectColour0B41Lists.
; Entry: X the slot. Exit: the slot given back (ClearEffectSlot1A31): A the colour's high byte, Y 3, N and Z from A, X kept. Clobbers zTemp00-01, zTemp08-0B.
EffectColour0B41:
.a8
.i8
    lda ScriptSlotScript,x
    bmi @at0
    asl a
    asl a
    adc #<EffectColourSharedLists   ; the overlay's pointer at $9406, here the table's address
    sta <zTemp00
    lda #$00
    adc #>EffectColourSharedLists
    sta <zTemp01
    bra @at1
@at0:
    asl a
    asl a
    adc #<EffectColour0B41Lists
    sta <zTemp00
    lda #$00
    adc #>EffectColour0B41Lists
    sta <zTemp01
@at1:
    ldy #$00
    lda (<zTemp00),y
    sta <zTemp08
    iny
    lda (<zTemp00),y
    sta <zTemp09
    iny
    lda (<zTemp00),y
    sta <zTemp0A
    iny
    lda (<zTemp00),y
    sta <zTemp0B
    CALL ColourSet                 ; zTemp08/09 the colour's number, zTemp0A/0B the SNES colour
    JUMP ClearEffectSlot1A31

; @original EffectFade0EB1 6C:8362
; WHAT IT DOES: Kind 2 of the palette effects: fades palettes down a step a round; as EffectFade1A31 with this
; overlay's table of lists for a negative list number ($89DF), Stage 09's overlay.
; HOW: The original's body. The palette is read and written back by ColourReadPalette and ColourWritePalette (zTemp08/09 the colour number) and the step down of the
; colours of SavedColoursLo is ColourFadeBuffer (the original's per-field loop, on SNES words).
; The list pointer of a list number below $80 is the address of EffectColourSharedLists; for $80 and up EffectFade0EB1Lists.
; Entry: X the slot. Exit: while waiting, A the timer, N and Z from its new value; at a list's end A $FF, Z and C set, X $20 when a
; palette was changed (else the slot), Y the list's place, V from the last subtract run (else kept). Clobbers zTemp00-02, zTemp08-09, zBiosAl-Ah.
EffectFade0EB1:
.a8
.i8
    lda ScriptSlotTimer,x
    beq @at0
    dec ScriptSlotTimer,x
    rts
@at0:
    inc ScriptSlotField24,x
    lda ScriptSlotField24,x
    cmp #$08
    bcc @at1
    JUMP ClearEffectSlot1A31
@at1:
    lda ScriptSlotScript,x
    asl a
    tay
    bcc @at2
    lda EffectFade0EB1Lists,y
    sta <zTemp00
    lda EffectFade0EB1Lists+1,y
    sta <zTemp01
    bra @at3
@at2:
    lda #<EffectColourSharedLists              ; the overlay's pointer at $9402, here the table's address
    sta <zBiosAl
    lda #>EffectColourSharedLists
    sta <zBiosAh
    lda (<zBiosAl),y
    sta <zTemp00
    iny
    lda (<zBiosAl),y
    sta <zTemp01
@at3:
    ldy #$00
    lda (<zTemp00),y
    sta ScriptSlotTimer,x
    iny
@at9:
    lda (<zTemp00),y
    cmp #$FF
    bne @at4
    rts
@at4:
    sta <zTemp08
    iny
    lda (<zTemp00),y
    sta <zTemp09
    iny
    CALL ColourReadPalette      ; the palette at zTemp08/09: its 16 colours, SNES words, into SavedColoursLo
    CALL ColourFadeBuffer       ; each one step down (the SNES levels of the game's levels one lower)
    ldx #$20                    ; the original's loop leaves X $20
    CALL ColourWritePalette     ; and back
    jmp @at9

; @original EffectColour0EB1 6C:84FF
; WHAT IT DOES: Kind 3 of the palette effects; as EffectColour1A31 with this overlay's table of lists for a
; negative list number ($89DF), Stage 09's overlay.
; HOW: The original's body. The four stores to the colour chip are ColourSet (number zTemp08/09, SNES colour zTemp0A/0B); the list
; pointer of a list number below $80 is EffectColourSharedLists, from $80 up EffectColour0EB1Lists.
; Entry: X the slot. Exit: the slot given back (ClearEffectSlot1A31): A the colour's high byte, Y 3, N and Z from A, X kept. Clobbers zTemp00-01, zTemp08-0B.
EffectColour0EB1:
.a8
.i8
    lda ScriptSlotScript,x
    bmi @at0
    asl a
    asl a
    adc #<EffectColourSharedLists   ; the overlay's pointer at $9406, here the table's address
    sta <zTemp00
    lda #$00
    adc #>EffectColourSharedLists
    sta <zTemp01
    bra @at1
@at0:
    asl a
    asl a
    adc #<EffectColour0EB1Lists
    sta <zTemp00
    lda #$00
    adc #>EffectColour0EB1Lists
    sta <zTemp01
@at1:
    ldy #$00
    lda (<zTemp00),y
    sta <zTemp08
    iny
    lda (<zTemp00),y
    sta <zTemp09
    iny
    lda (<zTemp00),y
    sta <zTemp0A
    iny
    lda (<zTemp00),y
    sta <zTemp0B
    CALL ColourSet                 ; zTemp08/09 the colour's number, zTemp0A/0B the SNES colour
    JUMP ClearEffectSlot1A31

; @original EffectFade10C1 6C:8362
; WHAT IT DOES: Kind 2 of the palette effects: fades palettes down a step a round; as EffectFade1A31 with this
; overlay's table of lists for a negative list number ($8A25), Secret stage 0A's overlay.
; HOW: The original's body. The palette is read and written back by ColourReadPalette and ColourWritePalette (zTemp08/09 the colour number) and the step down of the
; colours of SavedColoursLo is ColourFadeBuffer (the original's per-field loop, on SNES words).
; The list pointer of a list number below $80 is the address of EffectColourSharedLists; for $80 and up EffectFade10C1Lists.
; Entry: X the slot. Exit: while waiting, A the timer, N and Z from its new value; at a list's end A $FF, Z and C set, X $20 when a
; palette was changed (else the slot), Y the list's place, V from the last subtract run (else kept). Clobbers zTemp00-02, zTemp08-09, zBiosAl-Ah.
EffectFade10C1:
.a8
.i8
    lda ScriptSlotTimer,x
    beq @at0
    dec ScriptSlotTimer,x
    rts
@at0:
    inc ScriptSlotField24,x
    lda ScriptSlotField24,x
    cmp #$08
    bcc @at1
    JUMP ClearEffectSlot1A31
@at1:
    lda ScriptSlotScript,x
    asl a
    tay
    bcc @at2
    lda EffectFade10C1Lists,y
    sta <zTemp00
    lda EffectFade10C1Lists+1,y
    sta <zTemp01
    bra @at3
@at2:
    lda #<EffectColourSharedLists              ; the overlay's pointer at $9402, here the table's address
    sta <zBiosAl
    lda #>EffectColourSharedLists
    sta <zBiosAh
    lda (<zBiosAl),y
    sta <zTemp00
    iny
    lda (<zBiosAl),y
    sta <zTemp01
@at3:
    ldy #$00
    lda (<zTemp00),y
    sta ScriptSlotTimer,x
    iny
@at9:
    lda (<zTemp00),y
    cmp #$FF
    bne @at4
    rts
@at4:
    sta <zTemp08
    iny
    lda (<zTemp00),y
    sta <zTemp09
    iny
    CALL ColourReadPalette      ; the palette at zTemp08/09: its 16 colours, SNES words, into SavedColoursLo
    CALL ColourFadeBuffer       ; each one step down (the SNES levels of the game's levels one lower)
    ldx #$20                    ; the original's loop leaves X $20
    CALL ColourWritePalette     ; and back
    jmp @at9

; @original EffectColour10C1 6C:84FF
; WHAT IT DOES: Kind 3 of the palette effects; as EffectColour1A31 with this overlay's table of lists for a
; negative list number ($8A25), Secret stage 0A's overlay.
; HOW: The original's body. The four stores to the colour chip are ColourSet (number zTemp08/09, SNES colour zTemp0A/0B); the list
; pointer of a list number below $80 is EffectColourSharedLists, from $80 up EffectColour10C1Lists.
; Entry: X the slot. Exit: the slot given back (ClearEffectSlot1A31): A the colour's high byte, Y 3, N and Z from A, X kept. Clobbers zTemp00-01, zTemp08-0B.
EffectColour10C1:
.a8
.i8
    lda ScriptSlotScript,x
    bmi @at0
    asl a
    asl a
    adc #<EffectColourSharedLists   ; the overlay's pointer at $9406, here the table's address
    sta <zTemp00
    lda #$00
    adc #>EffectColourSharedLists
    sta <zTemp01
    bra @at1
@at0:
    asl a
    asl a
    adc #<EffectColour10C1Lists
    sta <zTemp00
    lda #$00
    adc #>EffectColour10C1Lists
    sta <zTemp01
@at1:
    ldy #$00
    lda (<zTemp00),y
    sta <zTemp08
    iny
    lda (<zTemp00),y
    sta <zTemp09
    iny
    lda (<zTemp00),y
    sta <zTemp0A
    iny
    lda (<zTemp00),y
    sta <zTemp0B
    CALL ColourSet                 ; zTemp08/09 the colour's number, zTemp0A/0B the SNES colour
    JUMP ClearEffectSlot1A31

; @original EffectFade12D1 6C:8362
; WHAT IT DOES: Kind 2 of the palette effects: fades palettes down a step a round; as EffectFade1A31 with this
; overlay's table of lists for a negative list number ($8A0B), Stage 0C's overlay.
; HOW: The original's body. The palette is read and written back by ColourReadPalette and ColourWritePalette (zTemp08/09 the colour number) and the step down of the
; colours of SavedColoursLo is ColourFadeBuffer (the original's per-field loop, on SNES words).
; The list pointer of a list number below $80 is the address of EffectColourSharedLists; for $80 and up EffectFade12D1Lists.
; Entry: X the slot. Exit: while waiting, A the timer, N and Z from its new value; at a list's end A $FF, Z and C set, X $20 when a
; palette was changed (else the slot), Y the list's place, V from the last subtract run (else kept). Clobbers zTemp00-02, zTemp08-09, zBiosAl-Ah.
EffectFade12D1:
.a8
.i8
    lda ScriptSlotTimer,x
    beq @at0
    dec ScriptSlotTimer,x
    rts
@at0:
    inc ScriptSlotField24,x
    lda ScriptSlotField24,x
    cmp #$08
    bcc @at1
    JUMP ClearEffectSlot1A31
@at1:
    lda ScriptSlotScript,x
    asl a
    tay
    bcc @at2
    lda EffectFade12D1Lists,y
    sta <zTemp00
    lda EffectFade12D1Lists+1,y
    sta <zTemp01
    bra @at3
@at2:
    lda #<EffectColourSharedLists              ; the overlay's pointer at $9402, here the table's address
    sta <zBiosAl
    lda #>EffectColourSharedLists
    sta <zBiosAh
    lda (<zBiosAl),y
    sta <zTemp00
    iny
    lda (<zBiosAl),y
    sta <zTemp01
@at3:
    ldy #$00
    lda (<zTemp00),y
    sta ScriptSlotTimer,x
    iny
@at9:
    lda (<zTemp00),y
    cmp #$FF
    bne @at4
    rts
@at4:
    sta <zTemp08
    iny
    lda (<zTemp00),y
    sta <zTemp09
    iny
    CALL ColourReadPalette      ; the palette at zTemp08/09: its 16 colours, SNES words, into SavedColoursLo
    CALL ColourFadeBuffer       ; each one step down (the SNES levels of the game's levels one lower)
    ldx #$20                    ; the original's loop leaves X $20
    CALL ColourWritePalette     ; and back
    jmp @at9

; @original EffectColour12D1 6C:84FF
; WHAT IT DOES: Kind 3 of the palette effects; as EffectColour1A31 with this overlay's table of lists for a
; negative list number ($8A0B), Stage 0C's overlay.
; HOW: The original's body. The four stores to the colour chip are ColourSet (number zTemp08/09, SNES colour zTemp0A/0B); the list
; pointer of a list number below $80 is EffectColourSharedLists, from $80 up EffectColour12D1Lists.
; Entry: X the slot. Exit: the slot given back (ClearEffectSlot1A31): A the colour's high byte, Y 3, N and Z from A, X kept. Clobbers zTemp00-01, zTemp08-0B.
EffectColour12D1:
.a8
.i8
    lda ScriptSlotScript,x
    bmi @at0
    asl a
    asl a
    adc #<EffectColourSharedLists   ; the overlay's pointer at $9406, here the table's address
    sta <zTemp00
    lda #$00
    adc #>EffectColourSharedLists
    sta <zTemp01
    bra @at1
@at0:
    asl a
    asl a
    adc #<EffectColour12D1Lists
    sta <zTemp00
    lda #$00
    adc #>EffectColour12D1Lists
    sta <zTemp01
@at1:
    ldy #$00
    lda (<zTemp00),y
    sta <zTemp08
    iny
    lda (<zTemp00),y
    sta <zTemp09
    iny
    lda (<zTemp00),y
    sta <zTemp0A
    iny
    lda (<zTemp00),y
    sta <zTemp0B
    CALL ColourSet                 ; zTemp08/09 the colour's number, zTemp0A/0B the SNES colour
    JUMP ClearEffectSlot1A31

; @original EffectFade1611 6C:8362
; WHAT IT DOES: Kind 2 of the palette effects: fades palettes down a step a round; as EffectFade1A31 with this
; overlay's table of lists for a negative list number ($89E1), Stage 0E's overlay.
; HOW: The original's body. The palette is read and written back by ColourReadPalette and ColourWritePalette (zTemp08/09 the colour number) and the step down of the
; colours of SavedColoursLo is ColourFadeBuffer (the original's per-field loop, on SNES words).
; The list pointer of a list number below $80 is the address of EffectColourSharedLists; for $80 and up EffectFade1611Lists.
; Entry: X the slot. Exit: while waiting, A the timer, N and Z from its new value; at a list's end A $FF, Z and C set, X $20 when a
; palette was changed (else the slot), Y the list's place, V from the last subtract run (else kept). Clobbers zTemp00-02, zTemp08-09, zBiosAl-Ah.
EffectFade1611:
.a8
.i8
    lda ScriptSlotTimer,x
    beq @at0
    dec ScriptSlotTimer,x
    rts
@at0:
    inc ScriptSlotField24,x
    lda ScriptSlotField24,x
    cmp #$08
    bcc @at1
    JUMP ClearEffectSlot1A31
@at1:
    lda ScriptSlotScript,x
    asl a
    tay
    bcc @at2
    lda EffectFade1611Lists,y
    sta <zTemp00
    lda EffectFade1611Lists+1,y
    sta <zTemp01
    bra @at3
@at2:
    lda #<EffectColourSharedLists              ; the overlay's pointer at $9402, here the table's address
    sta <zBiosAl
    lda #>EffectColourSharedLists
    sta <zBiosAh
    lda (<zBiosAl),y
    sta <zTemp00
    iny
    lda (<zBiosAl),y
    sta <zTemp01
@at3:
    ldy #$00
    lda (<zTemp00),y
    sta ScriptSlotTimer,x
    iny
@at9:
    lda (<zTemp00),y
    cmp #$FF
    bne @at4
    rts
@at4:
    sta <zTemp08
    iny
    lda (<zTemp00),y
    sta <zTemp09
    iny
    CALL ColourReadPalette      ; the palette at zTemp08/09: its 16 colours, SNES words, into SavedColoursLo
    CALL ColourFadeBuffer       ; each one step down (the SNES levels of the game's levels one lower)
    ldx #$20                    ; the original's loop leaves X $20
    CALL ColourWritePalette     ; and back
    jmp @at9

; @original EffectColour1611 6C:84FF
; WHAT IT DOES: Kind 3 of the palette effects; as EffectColour1A31 with this overlay's table of lists for a
; negative list number ($89E1), Stage 0E's overlay.
; HOW: The original's body. The four stores to the colour chip are ColourSet (number zTemp08/09, SNES colour zTemp0A/0B); the list
; pointer of a list number below $80 is EffectColourSharedLists, from $80 up EffectColour1611Lists.
; Entry: X the slot. Exit: the slot given back (ClearEffectSlot1A31): A the colour's high byte, Y 3, N and Z from A, X kept. Clobbers zTemp00-01, zTemp08-0B.
EffectColour1611:
.a8
.i8
    lda ScriptSlotScript,x
    bmi @at0
    asl a
    asl a
    adc #<EffectColourSharedLists   ; the overlay's pointer at $9406, here the table's address
    sta <zTemp00
    lda #$00
    adc #>EffectColourSharedLists
    sta <zTemp01
    bra @at1
@at0:
    asl a
    asl a
    adc #<EffectColour1611Lists
    sta <zTemp00
    lda #$00
    adc #>EffectColour1611Lists
    sta <zTemp01
@at1:
    ldy #$00
    lda (<zTemp00),y
    sta <zTemp08
    iny
    lda (<zTemp00),y
    sta <zTemp09
    iny
    lda (<zTemp00),y
    sta <zTemp0A
    iny
    lda (<zTemp00),y
    sta <zTemp0B
    CALL ColourSet                 ; zTemp08/09 the colour's number, zTemp0A/0B the SNES colour
    JUMP ClearEffectSlot1A31

; @original EffectFade16C1 6C:8362
; WHAT IT DOES: Kind 2 of the palette effects: fades palettes down a step a round; as EffectFade1A31 with this
; overlay's table of lists for a negative list number ($89F3), Secret stage 0E's overlay.
; HOW: The original's body. The palette is read and written back by ColourReadPalette and ColourWritePalette (zTemp08/09 the colour number) and the step down of the
; colours of SavedColoursLo is ColourFadeBuffer (the original's per-field loop, on SNES words).
; The list pointer of a list number below $80 is the address of EffectColourSharedLists; for $80 and up EffectFade16C1Lists.
; Entry: X the slot. Exit: while waiting, A the timer, N and Z from its new value; at a list's end A $FF, Z and C set, X $20 when a
; palette was changed (else the slot), Y the list's place, V from the last subtract run (else kept). Clobbers zTemp00-02, zTemp08-09, zBiosAl-Ah.
EffectFade16C1:
.a8
.i8
    lda ScriptSlotTimer,x
    beq @at0
    dec ScriptSlotTimer,x
    rts
@at0:
    inc ScriptSlotField24,x
    lda ScriptSlotField24,x
    cmp #$08
    bcc @at1
    JUMP ClearEffectSlot1A31
@at1:
    lda ScriptSlotScript,x
    asl a
    tay
    bcc @at2
    lda EffectFade16C1Lists,y
    sta <zTemp00
    lda EffectFade16C1Lists+1,y
    sta <zTemp01
    bra @at3
@at2:
    lda #<EffectColourSharedLists              ; the overlay's pointer at $9402, here the table's address
    sta <zBiosAl
    lda #>EffectColourSharedLists
    sta <zBiosAh
    lda (<zBiosAl),y
    sta <zTemp00
    iny
    lda (<zBiosAl),y
    sta <zTemp01
@at3:
    ldy #$00
    lda (<zTemp00),y
    sta ScriptSlotTimer,x
    iny
@at9:
    lda (<zTemp00),y
    cmp #$FF
    bne @at4
    rts
@at4:
    sta <zTemp08
    iny
    lda (<zTemp00),y
    sta <zTemp09
    iny
    CALL ColourReadPalette      ; the palette at zTemp08/09: its 16 colours, SNES words, into SavedColoursLo
    CALL ColourFadeBuffer       ; each one step down (the SNES levels of the game's levels one lower)
    ldx #$20                    ; the original's loop leaves X $20
    CALL ColourWritePalette     ; and back
    jmp @at9

; @original EffectColour16C1 6C:84FF
; WHAT IT DOES: Kind 3 of the palette effects; as EffectColour1A31 with this overlay's table of lists for a
; negative list number ($89F3), Secret stage 0E's overlay.
; HOW: The original's body. The four stores to the colour chip are ColourSet (number zTemp08/09, SNES colour zTemp0A/0B); the list
; pointer of a list number below $80 is EffectColourSharedLists, from $80 up EffectColour16C1Lists.
; Entry: X the slot. Exit: the slot given back (ClearEffectSlot1A31): A the colour's high byte, Y 3, N and Z from A, X kept. Clobbers zTemp00-01, zTemp08-0B.
EffectColour16C1:
.a8
.i8
    lda ScriptSlotScript,x
    bmi @at0
    asl a
    asl a
    adc #<EffectColourSharedLists   ; the overlay's pointer at $9406, here the table's address
    sta <zTemp00
    lda #$00
    adc #>EffectColourSharedLists
    sta <zTemp01
    bra @at1
@at0:
    asl a
    asl a
    adc #<EffectColour16C1Lists
    sta <zTemp00
    lda #$00
    adc #>EffectColour16C1Lists
    sta <zTemp01
@at1:
    ldy #$00
    lda (<zTemp00),y
    sta <zTemp08
    iny
    lda (<zTemp00),y
    sta <zTemp09
    iny
    lda (<zTemp00),y
    sta <zTemp0A
    iny
    lda (<zTemp00),y
    sta <zTemp0B
    CALL ColourSet                 ; zTemp08/09 the colour's number, zTemp0A/0B the SNES colour
    JUMP ClearEffectSlot1A31

; @original EffectFade0251 6C:8362
; WHAT IT DOES: Kind 2 of the palette effects: fades palettes down a step a round; as EffectFade1A31 with the overlay at
; sector 0251's table of lists for a negative list number ($89E5).
; HOW: The original's body. The palette is read and written back by ColourReadPalette and ColourWritePalette (zTemp08/09 the colour number) and the step down of the
; colours of SavedColoursLo is ColourFadeBuffer (the original's per-field loop, on SNES words).
; The list pointer of a list number below $80 is the address of EffectColourSharedLists; for $80 and up EffectFade0251Lists.
; Entry: X the slot. Exit: while waiting, A the timer, N and Z from its new value; at a list's end A $FF, Z and C set, X $20 when a
; palette was changed (else the slot), Y the list's place, V from the last subtract run (else kept). Clobbers zTemp00-02, zTemp08-09, zBiosAl-Ah.
EffectFade0251:
.a8
.i8
    lda ScriptSlotTimer,x
    beq @at0
    dec ScriptSlotTimer,x
    rts
@at0:
    inc ScriptSlotField24,x
    lda ScriptSlotField24,x
    cmp #$08
    bcc @at1
    JUMP ClearEffectSlot1A31
@at1:
    lda ScriptSlotScript,x
    asl a
    tay
    bcc @at2
    lda EffectFade0251Lists,y
    sta <zTemp00
    lda EffectFade0251Lists+1,y
    sta <zTemp01
    bra @at3
@at2:
    lda #<EffectColourSharedLists              ; the overlay's pointer at $9402, here the table's address
    sta <zBiosAl
    lda #>EffectColourSharedLists
    sta <zBiosAh
    lda (<zBiosAl),y
    sta <zTemp00
    iny
    lda (<zBiosAl),y
    sta <zTemp01
@at3:
    ldy #$00
    lda (<zTemp00),y
    sta ScriptSlotTimer,x
    iny
@at9:
    lda (<zTemp00),y
    cmp #$FF
    bne @at4
    rts
@at4:
    sta <zTemp08
    iny
    lda (<zTemp00),y
    sta <zTemp09
    iny
    CALL ColourReadPalette      ; the palette at zTemp08/09: its 16 colours, SNES words, into SavedColoursLo
    CALL ColourFadeBuffer       ; each one step down (the SNES levels of the game's levels one lower)
    ldx #$20                    ; the original's loop leaves X $20
    CALL ColourWritePalette     ; and back
    jmp @at9

; @original EffectFade0511 6C:8362
; WHAT IT DOES: Kind 2 of the palette effects: fades palettes down a step a round; as EffectFade1A31 with the overlay at
; sector 0511's table of lists for a negative list number ($89DB).
; HOW: The original's body. The palette is read and written back by ColourReadPalette and ColourWritePalette (zTemp08/09 the colour number) and the step down of the
; colours of SavedColoursLo is ColourFadeBuffer (the original's per-field loop, on SNES words).
; The list pointer of a list number below $80 is the address of EffectColourSharedLists; for $80 and up EffectFade0511Lists.
; Entry: X the slot. Exit: while waiting, A the timer, N and Z from its new value; at a list's end A $FF, Z and C set, X $20 when a
; palette was changed (else the slot), Y the list's place, V from the last subtract run (else kept). Clobbers zTemp00-02, zTemp08-09, zBiosAl-Ah.
EffectFade0511:
.a8
.i8
    lda ScriptSlotTimer,x
    beq @at0
    dec ScriptSlotTimer,x
    rts
@at0:
    inc ScriptSlotField24,x
    lda ScriptSlotField24,x
    cmp #$08
    bcc @at1
    JUMP ClearEffectSlot1A31
@at1:
    lda ScriptSlotScript,x
    asl a
    tay
    bcc @at2
    lda EffectFade0511Lists,y
    sta <zTemp00
    lda EffectFade0511Lists+1,y
    sta <zTemp01
    bra @at3
@at2:
    lda #<EffectColourSharedLists              ; the overlay's pointer at $9402, here the table's address
    sta <zBiosAl
    lda #>EffectColourSharedLists
    sta <zBiosAh
    lda (<zBiosAl),y
    sta <zTemp00
    iny
    lda (<zBiosAl),y
    sta <zTemp01
@at3:
    ldy #$00
    lda (<zTemp00),y
    sta ScriptSlotTimer,x
    iny
@at9:
    lda (<zTemp00),y
    cmp #$FF
    bne @at4
    rts
@at4:
    sta <zTemp08
    iny
    lda (<zTemp00),y
    sta <zTemp09
    iny
    CALL ColourReadPalette      ; the palette at zTemp08/09: its 16 colours, SNES words, into SavedColoursLo
    CALL ColourFadeBuffer       ; each one step down (the SNES levels of the game's levels one lower)
    ldx #$20                    ; the original's loop leaves X $20
    CALL ColourWritePalette     ; and back
    jmp @at9

; @original EffectFade07D1 6C:8362
; WHAT IT DOES: Kind 2 of the palette effects: fades palettes down a step a round; as EffectFade1A31 with the overlay at
; sector 07D1's table of lists for a negative list number ($89E3).
; HOW: The original's body. The palette is read and written back by ColourReadPalette and ColourWritePalette (zTemp08/09 the colour number) and the step down of the
; colours of SavedColoursLo is ColourFadeBuffer (the original's per-field loop, on SNES words).
; The list pointer of a list number below $80 is the address of EffectColourSharedLists; for $80 and up EffectFade07D1Lists.
; Entry: X the slot. Exit: while waiting, A the timer, N and Z from its new value; at a list's end A $FF, Z and C set, X $20 when a
; palette was changed (else the slot), Y the list's place, V from the last subtract run (else kept). Clobbers zTemp00-02, zTemp08-09, zBiosAl-Ah.
EffectFade07D1:
.a8
.i8
    lda ScriptSlotTimer,x
    beq @at0
    dec ScriptSlotTimer,x
    rts
@at0:
    inc ScriptSlotField24,x
    lda ScriptSlotField24,x
    cmp #$08
    bcc @at1
    JUMP ClearEffectSlot1A31
@at1:
    lda ScriptSlotScript,x
    asl a
    tay
    bcc @at2
    lda EffectFade07D1Lists,y
    sta <zTemp00
    lda EffectFade07D1Lists+1,y
    sta <zTemp01
    bra @at3
@at2:
    lda #<EffectColourSharedLists              ; the overlay's pointer at $9402, here the table's address
    sta <zBiosAl
    lda #>EffectColourSharedLists
    sta <zBiosAh
    lda (<zBiosAl),y
    sta <zTemp00
    iny
    lda (<zBiosAl),y
    sta <zTemp01
@at3:
    ldy #$00
    lda (<zTemp00),y
    sta ScriptSlotTimer,x
    iny
@at9:
    lda (<zTemp00),y
    cmp #$FF
    bne @at4
    rts
@at4:
    sta <zTemp08
    iny
    lda (<zTemp00),y
    sta <zTemp09
    iny
    CALL ColourReadPalette      ; the palette at zTemp08/09: its 16 colours, SNES words, into SavedColoursLo
    CALL ColourFadeBuffer       ; each one step down (the SNES levels of the game's levels one lower)
    ldx #$20                    ; the original's loop leaves X $20
    CALL ColourWritePalette     ; and back
    jmp @at9

; @original EffectFade0931 6C:8362
; WHAT IT DOES: Kind 2 of the palette effects: fades palettes down a step a round; as EffectFade1A31 with the overlay at
; sector 0931's table of lists for a negative list number ($89D7).
; HOW: The original's body. The palette is read and written back by ColourReadPalette and ColourWritePalette (zTemp08/09 the colour number) and the step down of the
; colours of SavedColoursLo is ColourFadeBuffer (the original's per-field loop, on SNES words).
; The list pointer of a list number below $80 is the address of EffectColourSharedLists; for $80 and up EffectFade0931Lists.
; Entry: X the slot. Exit: while waiting, A the timer, N and Z from its new value; at a list's end A $FF, Z and C set, X $20 when a
; palette was changed (else the slot), Y the list's place, V from the last subtract run (else kept). Clobbers zTemp00-02, zTemp08-09, zBiosAl-Ah.
EffectFade0931:
.a8
.i8
    lda ScriptSlotTimer,x
    beq @at0
    dec ScriptSlotTimer,x
    rts
@at0:
    inc ScriptSlotField24,x
    lda ScriptSlotField24,x
    cmp #$08
    bcc @at1
    JUMP ClearEffectSlot1A31
@at1:
    lda ScriptSlotScript,x
    asl a
    tay
    bcc @at2
    lda EffectFade0931Lists,y
    sta <zTemp00
    lda EffectFade0931Lists+1,y
    sta <zTemp01
    bra @at3
@at2:
    lda #<EffectColourSharedLists              ; the overlay's pointer at $9402, here the table's address
    sta <zBiosAl
    lda #>EffectColourSharedLists
    sta <zBiosAh
    lda (<zBiosAl),y
    sta <zTemp00
    iny
    lda (<zBiosAl),y
    sta <zTemp01
@at3:
    ldy #$00
    lda (<zTemp00),y
    sta ScriptSlotTimer,x
    iny
@at9:
    lda (<zTemp00),y
    cmp #$FF
    bne @at4
    rts
@at4:
    sta <zTemp08
    iny
    lda (<zTemp00),y
    sta <zTemp09
    iny
    CALL ColourReadPalette      ; the palette at zTemp08/09: its 16 colours, SNES words, into SavedColoursLo
    CALL ColourFadeBuffer       ; each one step down (the SNES levels of the game's levels one lower)
    ldx #$20                    ; the original's loop leaves X $20
    CALL ColourWritePalette     ; and back
    jmp @at9

; @original EffectFade0BF1 6C:8362
; WHAT IT DOES: Kind 2 of the palette effects: fades palettes down a step a round; as EffectFade1A31 with the overlay at
; sector 0BF1's table of lists for a negative list number ($89C7).
; HOW: The original's body. The palette is read and written back by ColourReadPalette and ColourWritePalette (zTemp08/09 the colour number) and the step down of the
; colours of SavedColoursLo is ColourFadeBuffer (the original's per-field loop, on SNES words).
; The list pointer of a list number below $80 is the address of EffectColourSharedLists; for $80 and up EffectFade0BF1Lists.
; Entry: X the slot. Exit: while waiting, A the timer, N and Z from its new value; at a list's end A $FF, Z and C set, X $20 when a
; palette was changed (else the slot), Y the list's place, V from the last subtract run (else kept). Clobbers zTemp00-02, zTemp08-09, zBiosAl-Ah.
EffectFade0BF1:
.a8
.i8
    lda ScriptSlotTimer,x
    beq @at0
    dec ScriptSlotTimer,x
    rts
@at0:
    inc ScriptSlotField24,x
    lda ScriptSlotField24,x
    cmp #$08
    bcc @at1
    JUMP ClearEffectSlot1A31
@at1:
    lda ScriptSlotScript,x
    asl a
    tay
    bcc @at2
    lda EffectFade0BF1Lists,y
    sta <zTemp00
    lda EffectFade0BF1Lists+1,y
    sta <zTemp01
    bra @at3
@at2:
    lda #<EffectColourSharedLists              ; the overlay's pointer at $9402, here the table's address
    sta <zBiosAl
    lda #>EffectColourSharedLists
    sta <zBiosAh
    lda (<zBiosAl),y
    sta <zTemp00
    iny
    lda (<zBiosAl),y
    sta <zTemp01
@at3:
    ldy #$00
    lda (<zTemp00),y
    sta ScriptSlotTimer,x
    iny
@at9:
    lda (<zTemp00),y
    cmp #$FF
    bne @at4
    rts
@at4:
    sta <zTemp08
    iny
    lda (<zTemp00),y
    sta <zTemp09
    iny
    CALL ColourReadPalette      ; the palette at zTemp08/09: its 16 colours, SNES words, into SavedColoursLo
    CALL ColourFadeBuffer       ; each one step down (the SNES levels of the game's levels one lower)
    ldx #$20                    ; the original's loop leaves X $20
    CALL ColourWritePalette     ; and back
    jmp @at9

; @original EffectFade2707 6C:8362
; WHAT IT DOES: Kind 2 of the palette effects: fades palettes down a step a round; as EffectFade1A31 with the overlay at
; sector 2707's table of lists for a negative list number ($9414).
; HOW: The original's body. The palette is read and written back by ColourReadPalette and ColourWritePalette (zTemp08/09 the colour number) and the step down of the
; colours of SavedColoursLo is ColourFadeBuffer (the original's per-field loop, on SNES words).
; The list pointer of a list number below $80 is the address of EffectFade2707Lists; for $80 and up EffectFade2707Lists.
; Entry: X the slot. Exit: while waiting, A the timer, N and Z from its new value; at a list's end A $FF, Z and C set, X $20 when a
; palette was changed (else the slot), Y the list's place, V from the last subtract run (else kept). Clobbers zTemp00-02, zTemp08-09, zBiosAl-Ah.
EffectFade2707:
.a8
.i8
    lda ScriptSlotTimer,x
    beq @at0
    dec ScriptSlotTimer,x
    rts
@at0:
    inc ScriptSlotField24,x
    lda ScriptSlotField24,x
    cmp #$08
    bcc @at1
    JUMP ClearEffectSlot1A31
@at1:
    lda ScriptSlotScript,x
    asl a
    tay
    bcc @at2
    lda EffectFade2707Lists,y
    sta <zTemp00
    lda EffectFade2707Lists+1,y
    sta <zTemp01
    bra @at3
@at2:
    lda #<EffectFade2707Lists              ; the overlay's pointer at $9402, here the table's address
    sta <zBiosAl
    lda #>EffectFade2707Lists
    sta <zBiosAh
    lda (<zBiosAl),y
    sta <zTemp00
    iny
    lda (<zBiosAl),y
    sta <zTemp01
@at3:
    ldy #$00
    lda (<zTemp00),y
    sta ScriptSlotTimer,x
    iny
@at9:
    lda (<zTemp00),y
    cmp #$FF
    bne @at4
    rts
@at4:
    sta <zTemp08
    iny
    lda (<zTemp00),y
    sta <zTemp09
    iny
    CALL ColourReadPalette      ; the palette at zTemp08/09: its 16 colours, SNES words, into SavedColoursLo
    CALL ColourFadeBuffer       ; each one step down (the SNES levels of the game's levels one lower)
    ldx #$20                    ; the original's loop leaves X $20
    CALL ColourWritePalette     ; and back
    jmp @at9

; @original EffectColour0251 6C:84FF
; WHAT IT DOES: Kind 3 of the palette effects; as EffectColour1A31 with the overlay at sector 0251's table of lists for a
; negative list number ($8A0D).
; HOW: The original's body. The four stores to the colour chip are ColourSet (number zTemp08/09, SNES colour zTemp0A/0B); the list
; pointer of a list number below $80 is EffectColourSharedLists, from $80 up EffectColour0251Lists.
; Entry: X the slot. Exit: the slot given back (ClearEffectSlot1A31): A the colour's high byte, Y 3, N and Z from A, X kept. Clobbers zTemp00-01, zTemp08-0B.
EffectColour0251:
.a8
.i8
    lda ScriptSlotScript,x
    bmi @at0
    asl a
    asl a
    adc #<EffectColourSharedLists   ; the overlay's pointer at $9406, here the table's address
    sta <zTemp00
    lda #$00
    adc #>EffectColourSharedLists
    sta <zTemp01
    bra @at1
@at0:
    asl a
    asl a
    adc #<EffectColour0251Lists
    sta <zTemp00
    lda #$00
    adc #>EffectColour0251Lists
    sta <zTemp01
@at1:
    ldy #$00
    lda (<zTemp00),y
    sta <zTemp08
    iny
    lda (<zTemp00),y
    sta <zTemp09
    iny
    lda (<zTemp00),y
    sta <zTemp0A
    iny
    lda (<zTemp00),y
    sta <zTemp0B
    CALL ColourSet                 ; zTemp08/09 the colour's number, zTemp0A/0B the SNES colour
    JUMP ClearEffectSlot1A31

; @original EffectColour0511 6C:84FF
; WHAT IT DOES: Kind 3 of the palette effects; as EffectColour1A31 with the overlay at sector 0511's table of lists for a
; negative list number ($89DD).
; HOW: The original's body. The four stores to the colour chip are ColourSet (number zTemp08/09, SNES colour zTemp0A/0B); the list
; pointer of a list number below $80 is EffectColourSharedLists, from $80 up EffectColour0511Lists.
; Entry: X the slot. Exit: the slot given back (ClearEffectSlot1A31): A the colour's high byte, Y 3, N and Z from A, X kept. Clobbers zTemp00-01, zTemp08-0B.
EffectColour0511:
.a8
.i8
    lda ScriptSlotScript,x
    bmi @at0
    asl a
    asl a
    adc #<EffectColourSharedLists   ; the overlay's pointer at $9406, here the table's address
    sta <zTemp00
    lda #$00
    adc #>EffectColourSharedLists
    sta <zTemp01
    bra @at1
@at0:
    asl a
    asl a
    adc #<EffectColour0511Lists
    sta <zTemp00
    lda #$00
    adc #>EffectColour0511Lists
    sta <zTemp01
@at1:
    ldy #$00
    lda (<zTemp00),y
    sta <zTemp08
    iny
    lda (<zTemp00),y
    sta <zTemp09
    iny
    lda (<zTemp00),y
    sta <zTemp0A
    iny
    lda (<zTemp00),y
    sta <zTemp0B
    CALL ColourSet                 ; zTemp08/09 the colour's number, zTemp0A/0B the SNES colour
    JUMP ClearEffectSlot1A31

; @original EffectColour07D1 6C:84FF
; WHAT IT DOES: Kind 3 of the palette effects; as EffectColour1A31 with the overlay at sector 07D1's table of lists for a
; negative list number ($89E3).
; HOW: The original's body. The four stores to the colour chip are ColourSet (number zTemp08/09, SNES colour zTemp0A/0B); the list
; pointer of a list number below $80 is EffectColourSharedLists, from $80 up EffectColour07D1Lists.
; Entry: X the slot. Exit: the slot given back (ClearEffectSlot1A31): A the colour's high byte, Y 3, N and Z from A, X kept. Clobbers zTemp00-01, zTemp08-0B.
EffectColour07D1:
.a8
.i8
    lda ScriptSlotScript,x
    bmi @at0
    asl a
    asl a
    adc #<EffectColourSharedLists   ; the overlay's pointer at $9406, here the table's address
    sta <zTemp00
    lda #$00
    adc #>EffectColourSharedLists
    sta <zTemp01
    bra @at1
@at0:
    asl a
    asl a
    adc #<EffectColour07D1Lists
    sta <zTemp00
    lda #$00
    adc #>EffectColour07D1Lists
    sta <zTemp01
@at1:
    ldy #$00
    lda (<zTemp00),y
    sta <zTemp08
    iny
    lda (<zTemp00),y
    sta <zTemp09
    iny
    lda (<zTemp00),y
    sta <zTemp0A
    iny
    lda (<zTemp00),y
    sta <zTemp0B
    CALL ColourSet                 ; zTemp08/09 the colour's number, zTemp0A/0B the SNES colour
    JUMP ClearEffectSlot1A31

; @original EffectColour0931 6C:84FF
; WHAT IT DOES: Kind 3 of the palette effects; as EffectColour1A31 with the overlay at sector 0931's table of lists for a
; negative list number ($89D7).
; HOW: The original's body. The four stores to the colour chip are ColourSet (number zTemp08/09, SNES colour zTemp0A/0B); the list
; pointer of a list number below $80 is EffectColourSharedLists, from $80 up EffectColour0931Lists.
; Entry: X the slot. Exit: the slot given back (ClearEffectSlot1A31): A the colour's high byte, Y 3, N and Z from A, X kept. Clobbers zTemp00-01, zTemp08-0B.
EffectColour0931:
.a8
.i8
    lda ScriptSlotScript,x
    bmi @at0
    asl a
    asl a
    adc #<EffectColourSharedLists   ; the overlay's pointer at $9406, here the table's address
    sta <zTemp00
    lda #$00
    adc #>EffectColourSharedLists
    sta <zTemp01
    bra @at1
@at0:
    asl a
    asl a
    adc #<EffectColour0931Lists
    sta <zTemp00
    lda #$00
    adc #>EffectColour0931Lists
    sta <zTemp01
@at1:
    ldy #$00
    lda (<zTemp00),y
    sta <zTemp08
    iny
    lda (<zTemp00),y
    sta <zTemp09
    iny
    lda (<zTemp00),y
    sta <zTemp0A
    iny
    lda (<zTemp00),y
    sta <zTemp0B
    CALL ColourSet                 ; zTemp08/09 the colour's number, zTemp0A/0B the SNES colour
    JUMP ClearEffectSlot1A31

; @original EffectColour0BF1 6C:84FF
; WHAT IT DOES: Kind 3 of the palette effects; as EffectColour1A31 with the overlay at sector 0BF1's table of lists for a
; negative list number ($89C7).
; HOW: The original's body. The four stores to the colour chip are ColourSet (number zTemp08/09, SNES colour zTemp0A/0B); the list
; pointer of a list number below $80 is EffectColourSharedLists, from $80 up EffectColour0BF1Lists.
; Entry: X the slot. Exit: the slot given back (ClearEffectSlot1A31): A the colour's high byte, Y 3, N and Z from A, X kept. Clobbers zTemp00-01, zTemp08-0B.
EffectColour0BF1:
.a8
.i8
    lda ScriptSlotScript,x
    bmi @at0
    asl a
    asl a
    adc #<EffectColourSharedLists   ; the overlay's pointer at $9406, here the table's address
    sta <zTemp00
    lda #$00
    adc #>EffectColourSharedLists
    sta <zTemp01
    bra @at1
@at0:
    asl a
    asl a
    adc #<EffectColour0BF1Lists
    sta <zTemp00
    lda #$00
    adc #>EffectColour0BF1Lists
    sta <zTemp01
@at1:
    ldy #$00
    lda (<zTemp00),y
    sta <zTemp08
    iny
    lda (<zTemp00),y
    sta <zTemp09
    iny
    lda (<zTemp00),y
    sta <zTemp0A
    iny
    lda (<zTemp00),y
    sta <zTemp0B
    CALL ColourSet                 ; zTemp08/09 the colour's number, zTemp0A/0B the SNES colour
    JUMP ClearEffectSlot1A31

; ---- the tables (read from the disc by the build, snes/game/CONVENTIONS.md section 2) ----

; @disc load scene 5 0 16 18
; @disc ptrs EffectFade0251Lists 6C:89E5 4
; @disc bytes EffectFade0251ListData 6C:89ED 32
; @disc bytes EffectColour0251Lists 6C:8A0D 260 fmt=bbk

; @disc load scene 91
; @disc ptrs EffectFade2707Lists 6C:9414 5
; @disc bytes EffectFade2707ListData 6C:941E 67

; @disc load scene 5 0 22 24
; @disc bytes EffectColourSharedLists 6C:9438 260 fmt=bbk
; @disc bytes EffectColour05C1Lists 6C:89E5 260 fmt=bbk

; @disc load scene 5 0 25 27
; @disc words EffectFade0721Lists 6C:89E7 128
; @disc bytes EffectColour0721Lists 6C:89E7 260 fmt=bbk

; @disc load scene 5 0 31 33
; @disc words EffectFade0881Lists 6C:89E9 128
; @disc bytes EffectColour0881Lists 6C:89E9 260 fmt=bbk

; @disc load scene 5 0 43 45
; @disc words EffectFade0B41Lists 6C:8A01 128
; @disc bytes EffectColour0B41Lists 6C:8A01 260 fmt=bbk

; @disc load scene 5 0 58 60
; @disc words EffectFade0EB1Lists 6C:89DF 128
; @disc bytes EffectColour0EB1Lists 6C:89DF 260 fmt=bbk

; @disc load scene 5 0 67 69
; @disc words EffectFade10C1Lists 6C:8A25 128
; @disc bytes EffectColour10C1Lists 6C:8A25 260 fmt=bbk

; @disc load scene 5 0 73 75
; @disc words EffectFade12D1Lists 6C:8A0B 128
; @disc bytes EffectColour12D1Lists 6C:8A0B 260 fmt=bbk

; @disc load scene 5 0 79 81
; @disc words EffectFade1611Lists 6C:89E1 128
; @disc bytes EffectColour1611Lists 6C:89E1 260 fmt=bbk

; @disc load scene 5 0 82 84
; @disc words EffectFade16C1Lists 6C:89F3 128
; @disc bytes EffectColour16C1Lists 6C:89F3 260 fmt=bbk

; @disc load scene 5 0 19 21
; @disc words EffectFade0511Lists 6C:89DB 128
; @disc bytes EffectColour0511Lists 6C:89DD 260 fmt=bbk

; @disc load scene 5 0 28 30
; @disc words EffectFade07D1Lists 6C:89E3 128
; @disc bytes EffectColour07D1Lists 6C:89E3 260 fmt=bbk

; @disc load scene 5 0 34 36
; @disc words EffectFade0931Lists 6C:89D7 128
; @disc bytes EffectColour0931Lists 6C:89D7 260 fmt=bbk

; @disc load scene 5 0 46 48
; @disc words EffectFade0BF1Lists 6C:89C7 128
; @disc bytes EffectColour0BF1Lists 6C:89C7 260 fmt=bbk
