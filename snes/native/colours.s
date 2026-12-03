; colours (native): the stage's background colours written by CGRAM entry. SA-1 code in the game's conventions (snes/game/CONVENTIONS.md section 3): D = $3000,
; M = 1, X = 1 on entry and exit, reached with `CALL`. Every access to the engine's BW-RAM is long (`f:`). Format and contracts: snes/native_plan/format_colours.md.
;
; This replaces, for the background, the run-time place translation of snes/engine/bg_pal_core.s: PalPut / PutNext / BgMapPut (core:1811-2020), ColourGet / BgMapFirst
; (core:1851, 1882), ColourSet (core:213), ColourLoadBlock / LoadPackedPalette (core:359, 920), ColourReadPalette + ColourFadeBuffer + ColourWritePalette (core:193-299),
; ColourShadeBlock (core:347), the flash's save / fill / restore (core:763-812), TitleCycleColours (core:732), BgPalFlush (core:1219).
;
; Colours are SNES BGR555 words and a colour's place is its CGRAM entry (0-255) in EngCgram (engine.inc), the shadow SendCgram sends (kernel_scpu_nmi.s:172) for every
; palette (16 entries) whose EngCgDirty bit is set. A write that changes a word marks that word's palette through PalDirty (kernel_sa1_queue.s:190: charges the blank's
; budget, refused with C set when there is none); a refused palette's bit is kept in BgPalPend (bg_pal.inc) and ColourFlush asks again. No table from an original colour
; number to a place exists at run time: the CGRAM entries are in the data (tools/snes/native/colours.py), the lists' colour numbers were turned into them at build time.
; The sprite colours (original numbers $100-$1FF) are not touched here: obj_pal's (a run list's sprite part, a row with bit 15, is handed back to the caller).
;
; Run list (the data's form): per run `.word count, .word first` and, for the loads, `count` words; `.word 0` ends the list. `first` is a CGRAM entry; the run's colours
; go to the entries first .. first + count - 1.

.p816
.include "state.inc"
.include "engine.inc"
.include "bg_pal.inc"

.export ColourPut, ColourGet, ColourSetRow
.export ColourLoadRuns, ColourShadeRuns, ColourFadeRuns, ColourFillRuns, ColourSaveRuns, ColourRestoreRuns
.export ColourCycleStep, ColourFlush
.export ColStageSlotOf, ColStageTab         ; the stage data's index (index.inc): bg_pal_core.s StSelect

; the flash's save: 256 words at the all-colours save area (engine.inc: 1,024 bytes, free during stage play; the menus' fades use it outside the stage)
ColSaveBuf = PalSaveArea

.segment "CODE"
.a8
.i8

; Enter a routine that keeps A, X, Y and every flag: the flags and the three registers on the stack, 16-bit registers inside.
.macro ENTER16
    php
    rep #$30
.a16
.i16
    pha
    phx
    phy
.endmacro

.macro LEAVE8
    ply
    plx
    pla
    plp
.a8
.i8
.endmacro

; zTemp02/03 up by two (the run list's cursor). 16-bit A.
.macro NEXT2
    lda <zTemp02
    clc
    adc #$0002
    sta <zTemp02
.endmacro

; ================================================================================================================================
; Single colours
; ================================================================================================================================

; @original PalPut (bg_pal_core.s:1825) for a background colour, EffectColour*'s four stores to the colour chip (orig menu/effect_slots_b.s:8-45, kind 4)
; WHAT IT DOES: The colour zTemp0A/zTemp0B (SNES BGR555) is stored at CGRAM entry zTemp08 (0-255; zTemp09 is not read), and the entry's palette is marked to be sent when
; the word changed.
; Entry: zTemp08 the entry, zTemp0A/0B the colour. Exit: A, X, Y and every flag kept.
ColourPut:
.a8
.i8
    ENTER16
    lda <zTemp08
    and #$00FF
    asl a
    tax
    lda <zTemp0A
    cmp f:EngCgram,x
    beq @out
    sta f:EngCgram,x
    txa
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a                           ; byte offset / 32 = the palette
    jsr ColMarkPal
@out:
    LEAVE8
    rts

; @original ColourGet (bg_pal_core.s:1851) / the VCE read of the effects
; WHAT IT DOES: The colour of CGRAM entry zTemp08 (0-255) as the shadow holds it goes to zTemp0A/zTemp0B.
; Entry: zTemp08. Exit: zTemp0A/0B the colour; A, X, Y and every flag kept.
ColourGet:
.a8
.i8
    ENTER16
    lda <zTemp08
    and #$00FF
    asl a
    tax
    lda f:EngCgram,x
    sta <zTemp0A
    LEAVE8
    rts

; @original EffectColour* (kind 4): the colour list's row, read in place (orig menu/effect_slots_census.s kind 4; list data of tools/snes/native/colours.py: `_K4`)
; WHAT IT DOES: One row of a kind 4 list (two words: the CGRAM entry, the SNES colour) is read from (zTemp02) into zTemp08/09 and zTemp0A/0B, and put when the row names a
; background entry (zTemp09 = 0). A row whose word is $FFFF (the stage draws that colour nowhere) or has bit 15 set ($8100 + the original's sprite colour number: obj_'s)
; is not put: the caller reads zTemp09 (0 put; else not put, zTemp08/09 the row's word).
; Entry: zTemp02/03 the row (the caller's data bank). Exit: zTemp08/09, zTemp0A/0B the row; A, X, Y and every flag kept.
; @db caller
ColourSetRow:
.a8
.i8
    ENTER16
    lda (<zTemp02)
    sta <zTemp08
    ldy #$0002
    lda (<zTemp02),y
    sta <zTemp0A
    lda <zTemp08
    and #$FF00
    bne @out                        ; not a background entry
    lda <zTemp08
    asl a
    tax
    lda <zTemp0A
    cmp f:EngCgram,x
    beq @out
    sta f:EngCgram,x
    txa
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    jsr ColMarkPal
@out:
    LEAVE8
    rts

; ================================================================================================================================
; Run lists
; ================================================================================================================================

; @original LoadPackedPalette (0251:4BF; LoadPackedPaletteB/C/14E1/1531) and ColourLoadBlock (bg_pal_core.s:359, orig system/vram_update.s:1379-1425)
; WHAT IT DOES: Writes a list of runs with their colours into EngCgram: each run's words to the consecutive entries from its first; a palette is marked once for a run
; when a word of it changed. The list's end (the word 0) is passed: zTemp02/03 stands after it, so the sprite list that follows a load's background list is next.
; Entry: zTemp02/03 the run list (the caller's data bank). Exit: zTemp02/03 after the list's end word; A, X, Y and every flag kept.
; @db caller
ColourLoadRuns:
.a8
.i8
    ENTER16
    lda #$0000
    sta f:BgPalS                    ; no shade
    bra ColRuns

; @original EffectShade* (kind 3: orig menu/effect_slots_census.s:2594-2700: per colour ColourShadeWord + the colour set, the amounts of the round taken off each field)
; WHAT IT DOES: As ColourLoadRuns, but each colour of the list has the levels zTemp06 (0-7) taken off each of its channels first (the SNES levels of the original's;
; ShadeTab row zTemp06, 0 stays).
; Entry: zTemp02/03 the run list, zTemp06 the levels. Exit: as ColourLoadRuns.
; @db caller
ColourShadeRuns:
.a8
.i8
    ENTER16
    lda <zTemp06
    and #$0007
    asl a
    asl a
    asl a
    asl a
    asl a
    sta f:BgPalK32
    lda #$0001
    sta f:BgPalS                    ; shade
ColRuns:
.a16
.i16
@run:
    lda (<zTemp02)
    beq @end
    sta f:BgPalN                    ; the run's colours still to do
    NEXT2
    lda (<zTemp02)
    sta f:BgPalPal                  ; the first entry
    asl a
    tax
    NEXT2
    lda #$0000
    sta f:BgPalW                    ; 1 when a word changed
    ldy #$0000
@w:
    lda f:BgPalS
    beq @plain
    phx
    lda (<zTemp02),y
    jsr ColShadeWord
    plx
    bra @store
@plain:
    lda (<zTemp02),y
@store:
    cmp f:EngCgram,x
    beq @same
    sta f:EngCgram,x
    lda #$0001
    sta f:BgPalW
@same:
    inx
    inx
    iny
    iny
    lda f:BgPalN
    dec a
    sta f:BgPalN
    bne @w
    tya
    clc
    adc <zTemp02
    sta <zTemp02                    ; past the run's colours
    lda f:BgPalW
    beq @run
    txa
    lsr a
    dec a
    tay                             ; the run's last entry
    lda f:BgPalPal
    tax
    jsr ColMarkRange
    bra @run
@end:
    NEXT2                           ; past the end word
    LEAVE8
    rts

; @original EffectFade* (kind 2: orig menu/effect_slots_census.s:2486-2590: the palette's 16 colours read, each field one level lower, written back)
; WHAT IT DOES: Every entry of the runs (no colours in the list) goes one level down in each channel (0 stays): the SNES level of the original's level one lower
; (ShadeTab row 1), read from EngCgram and written back; palettes marked when a word changed.
; Entry: zTemp02/03 the run list (palette fade runs of the data: no colours). Exit: zTemp02/03 after the end word; A, X, Y and every flag kept.
; @db caller
ColourFadeRuns:
.a8
.i8
    ENTER16
    lda #$0020
    sta f:BgPalK32                  ; ShadeTab row 1
@run:
    lda (<zTemp02)
    beq @end
    sta f:BgPalN
    NEXT2
    lda (<zTemp02)
    sta f:BgPalPal
    asl a
    tax
    NEXT2
    lda #$0000
    sta f:BgPalW
@w:
    phx
    lda f:EngCgram,x
    jsr ColShadeWord
    plx
    cmp f:EngCgram,x
    beq @same
    sta f:EngCgram,x
    lda #$0001
    sta f:BgPalW
@same:
    inx
    inx
    lda f:BgPalN
    dec a
    sta f:BgPalN
    bne @w
    lda f:BgPalW
    beq @run
    txa
    lsr a
    dec a
    tay
    lda f:BgPalPal
    tax
    jsr ColMarkRange
    bra @run
@end:
    NEXT2
    LEAVE8
    rts

; @original EffectFlash* (kind 5: orig menu/effect_slots_census.s:2837-2900: each round fills every palette of the flash's list with one colour)
; WHAT IT DOES: Every entry of the runs (no colours in the list) is given the colour zTemp0A/0B; palettes marked when a word changed.
; Entry: zTemp02/03 the run list, zTemp0A/0B the colour. Exit: zTemp02/03 after the end word; A, X, Y and every flag kept.
; @db caller
ColourFillRuns:
.a8
.i8
    ENTER16
@run:
    lda (<zTemp02)
    beq @end
    sta f:BgPalN
    NEXT2
    lda (<zTemp02)
    sta f:BgPalPal
    asl a
    tax
    NEXT2
    lda #$0000
    sta f:BgPalW
@w:
    lda <zTemp0A
    cmp f:EngCgram,x
    beq @same
    sta f:EngCgram,x
    lda #$0001
    sta f:BgPalW
@same:
    inx
    inx
    lda f:BgPalN
    dec a
    sta f:BgPalN
    bne @w
    lda f:BgPalW
    beq @run
    txa
    lsr a
    dec a
    tay
    lda f:BgPalPal
    tax
    jsr ColMarkRange
    bra @run
@end:
    NEXT2
    LEAVE8
    rts

; @original the flash's first-round save (kind 5: `tai VCE_DATA_LO,SavedBackground1A31,$0200`, orig effect_slots_census.s:2837-2850)
; WHAT IT DOES: The colours of the entries of the runs go, in the list's order, to ColSaveBuf (PalSaveArea, at most 256 words). Only the stage layout's own entries are
; saved (the runs of the data's `_K5`), so the restore leaves the OBJ palettes obj_ keeps in CGRAM alone.
; Entry: zTemp02/03 the run list. Exit: zTemp02/03 after the end word; A, X, Y and every flag kept.
; @db caller
ColourSaveRuns:
.a8
.i8
    ENTER16
    ldy #$0000                      ; the buffer's offset
@run:
    lda (<zTemp02)
    beq @end
    sta f:BgPalN
    NEXT2
    lda (<zTemp02)
    asl a
    tax
    NEXT2
@w:
    lda f:EngCgram,x
    phx
    tyx
    sta f:ColSaveBuf,x
    plx
    inx
    inx
    iny
    iny
    lda f:BgPalN
    dec a
    sta f:BgPalN
    bne @w
    bra @run
@end:
    NEXT2
    LEAVE8
    rts

; @original EffectFlashEnd (kind 5: the saved colours written back, orig effect_slots_census.s:2905-2915)
; WHAT IT DOES: The words ColourSaveRuns saved go back to the entries of the same runs; each run's palettes marked when a word changed.
; Entry: zTemp02/03 the same run list. Exit: zTemp02/03 after the end word; A, X, Y and every flag kept.
; @db caller
ColourRestoreRuns:
.a8
.i8
    ENTER16
    ldy #$0000
@run:
    lda (<zTemp02)
    beq @end
    sta f:BgPalN
    NEXT2
    lda (<zTemp02)
    sta f:BgPalPal
    asl a
    tax
    NEXT2
    lda #$0000
    sta f:BgPalW
@w:
    phx
    tyx
    lda f:ColSaveBuf,x
    plx
    cmp f:EngCgram,x
    beq @same
    sta f:EngCgram,x
    lda #$0001
    sta f:BgPalW
@same:
    inx
    inx
    iny
    iny
    lda f:BgPalN
    dec a
    sta f:BgPalN
    bne @w
    lda f:BgPalW
    beq @run
    phy
    txa
    lsr a
    dec a
    tay
    lda f:BgPalPal
    tax
    jsr ColMarkRange
    ply
    bra @run
@end:
    NEXT2
    LEAVE8
    rts

; ================================================================================================================================
; The title's colour cycle, the sending of what was refused
; ================================================================================================================================

; @original TitleCycle 00C1:111 (orig menu/title.s:131-166: colour 0 + $49 each fourth frame, written to colours 0, $10, $20)
; WHAT IT DOES: The backdrop (CGRAM entry 0) is given step A of the cycle (CycleTab: the original's colour 0 after step A, 0-7, as an SNES word; made at build time).
; Colours $10 and $20 of the original are entry 0 of palettes 1 and 2: not drawn, so not written. The new colour is left in zTemp00/01 (for the caller's stop test).
; Entry: A the step (0-7; the low three bits are used). Exit: zTemp00/01 the colour; A, X, Y and every flag kept.
ColourCycleStep:
.a8
.i8
    ENTER16
    and #$0007
    asl a
    tax
    lda f:CycleTab,x
    sta <zTemp00
    cmp f:EngCgram
    beq @out
    sta f:EngCgram
    lda #$0000
    jsr ColMarkPal
@out:
    LEAVE8
    rts

; @original BgPalFlush (bg_pal_core.s:1219)
; WHAT IT DOES: Asks PalDirty again for each palette it refused earlier (bit in BgPalPend); the bit goes when the palette is taken.
; Entry: nothing. Exit: A, X, Y and every flag kept.
ColourFlush:
.a8
.i8
    ENTER16
    lda f:BgPalPend
    beq @out
    lda #$0000
    sta f:BgPalLoop
@l:
    lda f:BgPalLoop
    asl a
    tax
    lda f:ColBits,x
    sta f:BgPalMask
    and f:BgPalPend
    beq @next
    sep #$30
.a8
.i8
    lda f:BgPalLoop
    CALL PalDirty
    rep #$30
.a16
.i16
    bcs @next
    lda f:BgPalPend
    eor f:BgPalMask
    sta f:BgPalPend
@next:
    lda f:BgPalLoop
    inc a
    sta f:BgPalLoop
    cmp #$0010
    bcc @l
@out:
    LEAVE8
    rts

; ================================================================================================================================
; Inside (16-bit A and X, every access long)
; ================================================================================================================================
.a16
.i16

; Marks palette A (0-15) to be sent in the next blank (PalDirty charges the blank's budget; refused, BgPalPend keeps it). Keeps X and Y; clobbers A.
ColMarkPal:
    phx
    phy
    and #$000F
    sta f:BgPalPalM
    asl a
    tax
    lda f:ColBits,x
    sta f:BgPalMask
    and f:EngCgDirty
    bne @out                        ; already marked
    sep #$30
.a8
.i8
    lda f:BgPalPalM
    CALL PalDirty
    rep #$30
.a16
.i16
    bcc @out
    lda f:BgPalPend
    ora f:BgPalMask
    sta f:BgPalPend
@out:
    ply
    plx
    rts

; Marks every palette from the one of entry X to the one of entry Y (entries 0-255, X <= Y). Keeps X and Y; clobbers A.
ColMarkRange:
    phx
    phy
    txa
    lsr a
    lsr a
    lsr a
    lsr a
    sta f:BgPalLoop
    tya
    lsr a
    lsr a
    lsr a
    lsr a
    sta f:BgPalLoop2
@l:
    lda f:BgPalLoop
    jsr ColMarkPal
    lda f:BgPalLoop
    inc a
    sta f:BgPalLoop
    cmp f:BgPalLoop2
    bcc @l
    beq @l
    ply
    plx
    rts

; The colour in A (BGR555) with each channel taken to its ShadeTab row (the row's offset, 32 * levels, in BgPalK32): A the new colour. Clobbers X, BgPalTmp, BgPalTmp2.
ColShadeWord:
    sta f:BgPalTmp2
    and #$001F
    clc
    adc f:BgPalK32
    tax
    lda f:ShadeTab,x
    and #$00FF
    sta f:BgPalTmp                  ; red
    lda f:BgPalTmp2
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    and #$001F
    clc
    adc f:BgPalK32
    tax
    lda f:ShadeTab,x
    and #$00FF
    asl a
    asl a
    asl a
    asl a
    asl a
    ora f:BgPalTmp
    sta f:BgPalTmp                  ; + green
    lda f:BgPalTmp2
    xba
    and #$007C
    lsr a
    lsr a
    clc
    adc f:BgPalK32
    tax
    lda f:ShadeTab,x
    and #$00FF
    asl a
    asl a
    xba
    ora f:BgPalTmp                  ; + blue
    rts

ColBits:
.repeat 16, n
    .word 1 << n
.endrepeat

; ShadeTab (8 rows of 32) and CycleTab (8 words): tools/snes/native/colours.py
.include "../../build/snes/native/colours/levels.inc"

; ColStageSlotOf, ColStageTab (a stage id and character to its data): tools/snes/native/colours.py
.include "../../build/snes/native/colours/index.inc"
