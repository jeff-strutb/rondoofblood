; The ending overlays' palette fades that no read the game makes loads: asm/rondo/menu/effects_unrun.s converted for the SA-1.
; Conventions: snes/game/CONVENTIONS.md. The palette effect slots (ScriptSlot*) and the colour chip: the chip's ports, its block
; moves and the bank mapping are hardware and are CALLs to the names in snes/game/hw/effects_unrun.txt.
; Tables of the overlays (lists, colours, handler words by negative list number) are named as the original names them and are
; read by name (EffectLists..., FlashColours..., Overlay...Lists: see hw/effects_unrun.txt).

.p816
.include "state.inc"
.export EndingEffectFadeA, EndingEffectFadeB, EndingEffectFadeC, EndingEffectFadeD

.segment "CODE"
.a8
.i8

; @original EndingEffectFadeA 6C:8371
; WHAT IT DOES: A palette effect that fades palettes down: once its timer has run down it counts a round, gives the slot back after the
; eighth, and otherwise takes the list's palettes (an address of the VCE and a count each) and darkens every colour of them by one step
; in each of its three components, writing them back to the VCE.
; HOW: The slot's fields at $3C00 and up; the list through the pointer at $9402 (or a table at $9412); the VCE read into $3C60 by a TAI,
; changed word by word, and written back by a TIA.
; HOW (port): the colour chip's ports and block moves are the hardware: each is a CALL to the name in hw/effects_unrun.txt, A, X, Y and the flags kept as the original's instruction keeps them.
; WAITS: no.
; Entry: X the slot. Exit: while waiting, A the timer, N and Z from its new value; at a list's end A $FF, Z and C set, X $20 when a palette
; was changed (else the slot), Y the list's place, V from the last subtract run (else kept).
EndingEffectFadeA:
.a8
.i8
    lda a:ScriptSlotTimer,x
    beq @at0
    dec a:ScriptSlotTimer,x
    rts
@at0:
    inc a:ScriptSlotField24,x
    lda a:ScriptSlotField24,x
    cmp #$08
    bcc @at1
    jmp @clear_slot
@at1:
    lda a:ScriptSlotScript,x
    asl a
    tay
    bcc @at2
    lda a:EndingFadeNegativeListsA,y
    sta <zTemp00
    lda a:EndingFadeNegativeListsA+1,y
    sta <zTemp01
    bra @at3
@at2:
    lda a:EndingFadeCellA
    sta <zBiosAl
    lda a:EndingFadeCellA+1
    sta <zBiosAh
    lda (<zBiosAl),y
    sta <zTemp00
    iny
    lda (<zBiosAl),y
    sta <zTemp01
@at3:
    ldy #$00
    lda (<zTemp00),y
    sta a:ScriptSlotTimer,x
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
    CALL ColourReadPalette      ; the palette's 16 colours, SNES words, into SavedColoursLo
    CALL ColourFadeBuffer       ; each one step down (the SNES levels of the game's levels one lower)
    ldx #$20                    ; the original's loop leaves X $20
    CALL ColourWritePalette
    jmp @at9
@clear_slot:                    ; the original's EndingEffectList_at5 ($83xx): the slot given back
    stz ScriptSlotKind,x
    stz ScriptSlotScript,x
    stz ScriptSlotField18,x
    stz ScriptSlotField24,x
    stz ScriptSlotTimer,x
    stz ScriptSlotField3C,x
    stz ScriptSlotField48,x
    stz ScriptSlotField54,x
    rts

; @original EndingEffectFadeB 6C:8371
; WHAT IT DOES: A palette effect that fades palettes down: once its timer has run down it counts a round, gives the slot back after the
; eighth, and otherwise takes the list's palettes (an address of the VCE and a count each) and darkens every colour of them by one step
; in each of its three components, writing them back to the VCE.
; HOW: The slot's fields at $3C00 and up; the list through the pointer at $9402 (or a table at $940E); the VCE read into $3C60 by a TAI,
; changed word by word, and written back by a TIA.
; HOW (port): the colour chip's ports and block moves are the hardware: each is a CALL to the name in hw/effects_unrun.txt, A, X, Y and the flags kept as the original's instruction keeps them.
; WAITS: no.
; Entry: X the slot. Exit: while waiting, A the timer, N and Z from its new value; at a list's end A $FF, Z and C set, X $20 when a palette
; was changed (else the slot), Y the list's place, V from the last subtract run (else kept).
EndingEffectFadeB:
.a8
.i8
    lda a:ScriptSlotTimer,x
    beq @at0
    dec a:ScriptSlotTimer,x
    rts
@at0:
    inc a:ScriptSlotField24,x
    lda a:ScriptSlotField24,x
    cmp #$08
    bcc @at1
    jmp @clear_slot
@at1:
    lda a:ScriptSlotScript,x
    asl a
    tay
    bcc @at2
    lda a:EndingFadeNegativeListsB,y
    sta <zTemp00
    lda a:EndingFadeNegativeListsB+1,y
    sta <zTemp01
    bra @at3
@at2:
    lda a:EndingFadeCellB
    sta <zBiosAl
    lda a:EndingFadeCellB+1
    sta <zBiosAh
    lda (<zBiosAl),y
    sta <zTemp00
    iny
    lda (<zBiosAl),y
    sta <zTemp01
@at3:
    ldy #$00
    lda (<zTemp00),y
    sta a:ScriptSlotTimer,x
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
    CALL ColourReadPalette      ; the palette's 16 colours, SNES words, into SavedColoursLo
    CALL ColourFadeBuffer       ; each one step down (the SNES levels of the game's levels one lower)
    ldx #$20                    ; the original's loop leaves X $20
    CALL ColourWritePalette
    jmp @at9
@clear_slot:                    ; the original's EndingEffectList_at5 ($83xx): the slot given back
    stz ScriptSlotKind,x
    stz ScriptSlotScript,x
    stz ScriptSlotField18,x
    stz ScriptSlotField24,x
    stz ScriptSlotTimer,x
    stz ScriptSlotField3C,x
    stz ScriptSlotField48,x
    stz ScriptSlotField54,x
    rts

; @original EndingEffectFadeC 6C:8371
; WHAT IT DOES: A palette effect that fades palettes down: once its timer has run down it counts a round, gives the slot back after the
; eighth, and otherwise takes the list's palettes (an address of the VCE and a count each) and darkens every colour of them by one step
; in each of its three components, writing them back to the VCE.
; HOW: The slot's fields at $3C00 and up; the list through the pointer at $9402 (or a table at $9410); the VCE read into $3C60 by a TAI,
; changed word by word, and written back by a TIA.
; HOW (port): the colour chip's ports and block moves are the hardware: each is a CALL to the name in hw/effects_unrun.txt, A, X, Y and the flags kept as the original's instruction keeps them.
; WAITS: no.
; Entry: X the slot. Exit: while waiting, A the timer, N and Z from its new value; at a list's end A $FF, Z and C set, X $20 when a palette
; was changed (else the slot), Y the list's place, V from the last subtract run (else kept).
EndingEffectFadeC:
.a8
.i8
    lda a:ScriptSlotTimer,x
    beq @at0
    dec a:ScriptSlotTimer,x
    rts
@at0:
    inc a:ScriptSlotField24,x
    lda a:ScriptSlotField24,x
    cmp #$08
    bcc @at1
    jmp @clear_slot
@at1:
    lda a:ScriptSlotScript,x
    asl a
    tay
    bcc @at2
    lda a:EndingFadeNegativeListsC,y
    sta <zTemp00
    lda a:EndingFadeNegativeListsC+1,y
    sta <zTemp01
    bra @at3
@at2:
    lda a:EndingFadeCellC
    sta <zBiosAl
    lda a:EndingFadeCellC+1
    sta <zBiosAh
    lda (<zBiosAl),y
    sta <zTemp00
    iny
    lda (<zBiosAl),y
    sta <zTemp01
@at3:
    ldy #$00
    lda (<zTemp00),y
    sta a:ScriptSlotTimer,x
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
    CALL ColourReadPalette      ; the palette's 16 colours, SNES words, into SavedColoursLo
    CALL ColourFadeBuffer       ; each one step down (the SNES levels of the game's levels one lower)
    ldx #$20                    ; the original's loop leaves X $20
    CALL ColourWritePalette
    jmp @at9
@clear_slot:                    ; the original's EndingEffectList_at5 ($83xx): the slot given back
    stz ScriptSlotKind,x
    stz ScriptSlotScript,x
    stz ScriptSlotField18,x
    stz ScriptSlotField24,x
    stz ScriptSlotTimer,x
    stz ScriptSlotField3C,x
    stz ScriptSlotField48,x
    stz ScriptSlotField54,x
    rts

; @original EndingEffectFadeD 6C:8371
; WHAT IT DOES: A palette effect that fades palettes down: once its timer has run down it counts a round, gives the slot back after the
; eighth, and otherwise takes the list's palettes (an address of the VCE and a count each) and darkens every colour of them by one step
; in each of its three components, writing them back to the VCE.
; HOW: The slot's fields at $3C00 and up; the list through the pointer at $9402 (or a table at $9416); the VCE read into $3C60 by a TAI,
; changed word by word, and written back by a TIA.
; HOW (port): the colour chip's ports and block moves are the hardware: each is a CALL to the name in hw/effects_unrun.txt, A, X, Y and the flags kept as the original's instruction keeps them.
; WAITS: no.
; Entry: X the slot. Exit: while waiting, A the timer, N and Z from its new value; at a list's end A $FF, Z and C set, X $20 when a palette
; was changed (else the slot), Y the list's place, V from the last subtract run (else kept).
EndingEffectFadeD:
.a8
.i8
    lda a:ScriptSlotTimer,x
    beq @at0
    dec a:ScriptSlotTimer,x
    rts
@at0:
    inc a:ScriptSlotField24,x
    lda a:ScriptSlotField24,x
    cmp #$08
    bcc @at1
    jmp @clear_slot
@at1:
    lda a:ScriptSlotScript,x
    asl a
    tay
    bcc @at2
    lda a:EndingFadeNegativeListsD,y
    sta <zTemp00
    lda a:EndingFadeNegativeListsD+1,y
    sta <zTemp01
    bra @at3
@at2:
    lda a:EndingFadeCellD
    sta <zBiosAl
    lda a:EndingFadeCellD+1
    sta <zBiosAh
    lda (<zBiosAl),y
    sta <zTemp00
    iny
    lda (<zBiosAl),y
    sta <zTemp01
@at3:
    ldy #$00
    lda (<zTemp00),y
    sta a:ScriptSlotTimer,x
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
    CALL ColourReadPalette      ; the palette's 16 colours, SNES words, into SavedColoursLo
    CALL ColourFadeBuffer       ; each one step down (the SNES levels of the game's levels one lower)
    ldx #$20                    ; the original's loop leaves X $20
    CALL ColourWritePalette
    jmp @at9
@clear_slot:                    ; the original's EndingEffectList_at5 ($83xx): the slot given back
    stz ScriptSlotKind,x
    stz ScriptSlotScript,x
    stz ScriptSlotField18,x
    stz ScriptSlotField24,x
    stz ScriptSlotTimer,x
    stz ScriptSlotField3C,x
    stz ScriptSlotField48,x
    stz ScriptSlotField54,x
    rts

; ---- overlay tables (item 1 of the integration follow-up): read from the disc by @disc, see INTEGRATION.txt
; the four ending overlays (sectors 1E65, 20C0, 224F, 23FA): negative fade tables, the overlay's own fade pointer, fade lists
; @disc load raw 1E65 6C 8
; @disc ptrs EndingFadeCellA 6C:9402 1
; @disc ptrs EndingFadeNegativeListsA 6C:9412 2
; @disc bytes EndingFadeDataA 6C:9416 35
; @disc load raw 20C0 6C 8
; @disc ptrs EndingFadeCellB 6C:9402 1
; @disc ptrs EndingFadeNegativeListsB 6C:940E 2
; @disc bytes EndingFadeDataB 6C:9412 33
; @disc load raw 224F 6C 8
; @disc ptrs EndingFadeCellC 6C:9402 1
; @disc ptrs EndingFadeNegativeListsC 6C:9410 2
; @disc bytes EndingFadeDataC 6C:9414 48
; @disc load raw 23FA 6C 8
; @disc ptrs EndingFadeCellD 6C:9402 1
; @disc ptrs EndingFadeNegativeListsD 6C:9416 2
; @disc bytes EndingFadeDataD 6C:941A 61
