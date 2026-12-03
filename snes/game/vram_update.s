; asm/rondo/system/vram_update.s converted for the SA-1: the routines that are not the video chip's. SelectBlockTablesA to P pick, for a
; block index, the two tables of the stage's tile blocks (pointers in zTemp0C and zTemp04). The VRAM and colour writers (CopyTileBlockToVram,
; VramListRun, the VramCommands, LoadPackedPalette) and the VRAM list pickers feeding them are not converted (snes/game/hw/vram_update.txt).
; Conventions: snes/game/player_input.s head.

.p816
.include "state.inc"

.export SelectBlockTables
.export SelectBlockTablesA, SelectBlockTablesB, SelectBlockTablesC, SelectBlockTablesD, SelectBlockTablesE, SelectBlockTablesF
.export SelectBlockTablesG, SelectBlockTablesH, SelectBlockTablesI, SelectBlockTablesJ, SelectBlockTablesK, SelectBlockTablesL
.export SelectBlockTablesM, SelectBlockTablesN, SelectBlockTablesO, SelectBlockTablesP

.segment "CODE"
.a8
.i8

; @original SelectBlockTables 6F:A80F (the routine at $A80F of the stage's $A000 bank; each stage's with its own two table addresses)
; WHAT IT DOES: Selects the tile block's two tables for the block index in A: zTemp0C the first table's entry (8 bytes a block), zTemp04
; the second's (64 bytes a block), for the stage in zStage.
; HOW: The stage's block tables are its $A9EC-$BFFF, which the room loader copies into StageBlockTiles; each stage's two tables are at
; its own offsets in that copy (BlockTabOffsets by slot: the operands of its two ADC pairs, less $A9EC, read from each bank on the disc).
; Entry: A the block index. Exit: A the second pointer's high byte, N and Z from it, C and V from its add (0: the sums stay below $10000), Y 0,
; X kept. Clobbers zTemp0C, zTemp0D, zTemp04 and zTemp05.
SelectBlockTables:
.a8
.i8
    phx
    pha
    CALL StageSlot
    asl a
    asl a
    tax                             ; slot * 4: the stage's two offsets
    pla
    pha
    rep #$20
.a16
    and #$00FF
    asl a
    asl a
    asl a                           ; 8 bytes a block
    clc
    adc BlockTabOffsets,x
    clc
    adc #.loword(StageBlockTiles)
    sta <zTemp0C
    sep #$20
.a8
    pla
    rep #$20
.a16
    and #$00FF
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a                           ; 64 bytes a block
    clc
    adc BlockTabOffsets+2,x
    clc
    adc #.loword(StageBlockTiles)
    sta <zTemp04
    sep #$20
.a8
    ldy #$00
    plx
    lda <zTemp05                    ; A the second pointer's high byte, N and Z from it
    rts

; Each stage's two block tables as offsets in StageBlockTiles (its $A9EC-$BFFF), in the slot order of stage_tables.s: the first table, the
; second. From each stage's own operands at $A81B/$A821 and $A82D/$A833 (layout 0) or at its own SelectBlockTables (10BD $AB9F, 12CD $AB98).
BlockTabOffsets:
    .word $00C0, $0000, $0600, $0000, $09C0, $0000, $0AC0, $0000   ; 024D 050D 07CD 092D
    .word $0BC0, $0000, $0640, $0000, $0CC0, $0000, $0B00, $0000   ; 0A8D 0BED 0D4D 0EAD
    .word $0900, $0000, $0C00, $0000, $0509, $0389, $0800, $0000   ; 100D 116D 12CD 160D
    .word $0280, $0000, $0100, $0000, $0140, $0000, $0140, $0000   ; 18CD 05BD 071D 087D
    .word $0140, $0000, $0140, $0000, $0100, $0000, $0140, $0000   ; 09DD 0B3D 0C9D 0DFD
    .word $0140, $0000, $0650, $0390, $0509, $0389, $0140, $0000   ; 0F5D 10BD 13ED 16BD

; @original SelectBlockTablesA 6F:A80F
; WHAT IT DOES: Selects the tile block's two tables for the block index in A: zTemp0C the first
; table's entry, zTemp04 the second's, for the stage whose overlay this is.
; HOW: select_block_tables, with this stage's tables at $AAAC and $A9EC.
; The tables are RAM the stage builds (MISSING STATE StageBlockTiles, the original's $A9EC of bank $6F): the first table (8 bytes a block: the bitmap
; for BitmapBitShifted) at +$00C0, the second (64 bytes a block) at +$0000; the pointers are native addresses of that state, so any caller
; reads them with its own data bank.
; Entry: A the block index. Exit: A the second pointer's high byte, N Z C V from its add, Y 0, X kept.
; Clobbers zTemp0C, zTemp0D, zTemp04 and zTemp05.
SelectBlockTablesA:
.a8
.i8
    pha
    stz <zTemp0D
    asl a
    rol <zTemp0D
    asl a
    rol <zTemp0D
    asl a
    rol <zTemp0D
    clc
    adc #<(StageBlockTiles+$00C0)
    sta <zTemp0C
    lda <zTemp0D
    adc #>(StageBlockTiles+$00C0)
    sta <zTemp0D
    pla
    stz <zTemp05
    ldy #$06
SelectBlockTablesA_at0:
    asl a
    rol <zTemp05
    dey
    bne SelectBlockTablesA_at0
    clc
    adc #<(StageBlockTiles+$0000)
    sta <zTemp04
    lda <zTemp05
    adc #>(StageBlockTiles+$0000)
    sta <zTemp05
    rts

; @original SelectBlockTablesB 6F:A80F
; WHAT IT DOES: Selects the tile block's two tables for the block index in A: zTemp0C the first
; table's entry, zTemp04 the second's, for the stage whose overlay this is.
; HOW: select_block_tables, with this stage's tables at $AFEC and $A9EC.
; The tables are RAM the stage builds (MISSING STATE StageBlockTiles, the original's $A9EC of bank $6F): the first table (8 bytes a block: the bitmap
; for BitmapBitShifted) at +$0600, the second (64 bytes a block) at +$0000; the pointers are native addresses of that state, so any caller
; reads them with its own data bank.
; Entry: A the block index. Exit: A the second pointer's high byte, N Z C V from its add, Y 0, X kept.
; Clobbers zTemp0C, zTemp0D, zTemp04 and zTemp05.
SelectBlockTablesB:
.a8
.i8
    pha
    stz <zTemp0D
    asl a
    rol <zTemp0D
    asl a
    rol <zTemp0D
    asl a
    rol <zTemp0D
    clc
    adc #<(StageBlockTiles+$0600)
    sta <zTemp0C
    lda <zTemp0D
    adc #>(StageBlockTiles+$0600)
    sta <zTemp0D
    pla
    stz <zTemp05
    ldy #$06
SelectBlockTablesB_at0:
    asl a
    rol <zTemp05
    dey
    bne SelectBlockTablesB_at0
    clc
    adc #<(StageBlockTiles+$0000)
    sta <zTemp04
    lda <zTemp05
    adc #>(StageBlockTiles+$0000)
    sta <zTemp05
    rts

; @original SelectBlockTablesC 6F:A80F
; WHAT IT DOES: Selects the tile block's two tables for the block index in A: zTemp0C the first
; table's entry, zTemp04 the second's, for the stage whose overlay this is.
; HOW: select_block_tables, with this stage's tables at $AAEC and $A9EC.
; The tables are RAM the stage builds (MISSING STATE StageBlockTiles, the original's $A9EC of bank $6F): the first table (8 bytes a block: the bitmap
; for BitmapBitShifted) at +$0100, the second (64 bytes a block) at +$0000; the pointers are native addresses of that state, so any caller
; reads them with its own data bank.
; Entry: A the block index. Exit: A the second pointer's high byte, N Z C V from its add, Y 0, X kept.
; Clobbers zTemp0C, zTemp0D, zTemp04 and zTemp05.
SelectBlockTablesC:
.a8
.i8
    pha
    stz <zTemp0D
    asl a
    rol <zTemp0D
    asl a
    rol <zTemp0D
    asl a
    rol <zTemp0D
    clc
    adc #<(StageBlockTiles+$0100)
    sta <zTemp0C
    lda <zTemp0D
    adc #>(StageBlockTiles+$0100)
    sta <zTemp0D
    pla
    stz <zTemp05
    ldy #$06
SelectBlockTablesC_at0:
    asl a
    rol <zTemp05
    dey
    bne SelectBlockTablesC_at0
    clc
    adc #<(StageBlockTiles+$0000)
    sta <zTemp04
    lda <zTemp05
    adc #>(StageBlockTiles+$0000)
    sta <zTemp05
    rts

; @original SelectBlockTablesD 6F:A80F
; WHAT IT DOES: Selects the tile block's two tables for the block index in A: zTemp0C the first
; table's entry, zTemp04 the second's, for the stage whose overlay this is.
; HOW: select_block_tables, with this stage's tables at $AB2C and $A9EC.
; The tables are RAM the stage builds (MISSING STATE StageBlockTiles, the original's $A9EC of bank $6F): the first table (8 bytes a block: the bitmap
; for BitmapBitShifted) at +$0140, the second (64 bytes a block) at +$0000; the pointers are native addresses of that state, so any caller
; reads them with its own data bank.
; Entry: A the block index. Exit: A the second pointer's high byte, N Z C V from its add, Y 0, X kept.
; Clobbers zTemp0C, zTemp0D, zTemp04 and zTemp05.
SelectBlockTablesD:
.a8
.i8
    pha
    stz <zTemp0D
    asl a
    rol <zTemp0D
    asl a
    rol <zTemp0D
    asl a
    rol <zTemp0D
    clc
    adc #<(StageBlockTiles+$0140)
    sta <zTemp0C
    lda <zTemp0D
    adc #>(StageBlockTiles+$0140)
    sta <zTemp0D
    pla
    stz <zTemp05
    ldy #$06
SelectBlockTablesD_at0:
    asl a
    rol <zTemp05
    dey
    bne SelectBlockTablesD_at0
    clc
    adc #<(StageBlockTiles+$0000)
    sta <zTemp04
    lda <zTemp05
    adc #>(StageBlockTiles+$0000)
    sta <zTemp05
    rts

; @original SelectBlockTablesE 6F:A80F
; WHAT IT DOES: Selects the tile block's two tables for the block index in A: zTemp0C the first
; table's entry, zTemp04 the second's, for the stage whose overlay this is.
; HOW: select_block_tables, with this stage's tables at $B3AC and $A9EC.
; The tables are RAM the stage builds (MISSING STATE StageBlockTiles, the original's $A9EC of bank $6F): the first table (8 bytes a block: the bitmap
; for BitmapBitShifted) at +$09C0, the second (64 bytes a block) at +$0000; the pointers are native addresses of that state, so any caller
; reads them with its own data bank.
; Entry: A the block index. Exit: A the second pointer's high byte, N Z C V from its add, Y 0, X kept.
; Clobbers zTemp0C, zTemp0D, zTemp04 and zTemp05.
SelectBlockTablesE:
.a8
.i8
    pha
    stz <zTemp0D
    asl a
    rol <zTemp0D
    asl a
    rol <zTemp0D
    asl a
    rol <zTemp0D
    clc
    adc #<(StageBlockTiles+$09C0)
    sta <zTemp0C
    lda <zTemp0D
    adc #>(StageBlockTiles+$09C0)
    sta <zTemp0D
    pla
    stz <zTemp05
    ldy #$06
SelectBlockTablesE_at0:
    asl a
    rol <zTemp05
    dey
    bne SelectBlockTablesE_at0
    clc
    adc #<(StageBlockTiles+$0000)
    sta <zTemp04
    lda <zTemp05
    adc #>(StageBlockTiles+$0000)
    sta <zTemp05
    rts

; @original SelectBlockTablesF 6F:A80F
; WHAT IT DOES: Selects the tile block's two tables for the block index in A: zTemp0C the first
; table's entry, zTemp04 the second's, for the stage whose overlay this is.
; HOW: select_block_tables, with this stage's tables at $B4AC and $A9EC.
; The tables are RAM the stage builds (MISSING STATE StageBlockTiles, the original's $A9EC of bank $6F): the first table (8 bytes a block: the bitmap
; for BitmapBitShifted) at +$0AC0, the second (64 bytes a block) at +$0000; the pointers are native addresses of that state, so any caller
; reads them with its own data bank.
; Entry: A the block index. Exit: A the second pointer's high byte, N Z C V from its add, Y 0, X kept.
; Clobbers zTemp0C, zTemp0D, zTemp04 and zTemp05.
SelectBlockTablesF:
.a8
.i8
    pha
    stz <zTemp0D
    asl a
    rol <zTemp0D
    asl a
    rol <zTemp0D
    asl a
    rol <zTemp0D
    clc
    adc #<(StageBlockTiles+$0AC0)
    sta <zTemp0C
    lda <zTemp0D
    adc #>(StageBlockTiles+$0AC0)
    sta <zTemp0D
    pla
    stz <zTemp05
    ldy #$06
SelectBlockTablesF_at0:
    asl a
    rol <zTemp05
    dey
    bne SelectBlockTablesF_at0
    clc
    adc #<(StageBlockTiles+$0000)
    sta <zTemp04
    lda <zTemp05
    adc #>(StageBlockTiles+$0000)
    sta <zTemp05
    rts

; @original SelectBlockTablesG 6F:A80F
; WHAT IT DOES: Selects the tile block's two tables for the block index in A: zTemp0C the first
; table's entry, zTemp04 the second's, for the stage whose overlay this is.
; HOW: select_block_tables, with this stage's tables at $B5AC and $A9EC.
; The tables are RAM the stage builds (MISSING STATE StageBlockTiles, the original's $A9EC of bank $6F): the first table (8 bytes a block: the bitmap
; for BitmapBitShifted) at +$0BC0, the second (64 bytes a block) at +$0000; the pointers are native addresses of that state, so any caller
; reads them with its own data bank.
; Entry: A the block index. Exit: A the second pointer's high byte, N Z C V from its add, Y 0, X kept.
; Clobbers zTemp0C, zTemp0D, zTemp04 and zTemp05.
SelectBlockTablesG:
.a8
.i8
    pha
    stz <zTemp0D
    asl a
    rol <zTemp0D
    asl a
    rol <zTemp0D
    asl a
    rol <zTemp0D
    clc
    adc #<(StageBlockTiles+$0BC0)
    sta <zTemp0C
    lda <zTemp0D
    adc #>(StageBlockTiles+$0BC0)
    sta <zTemp0D
    pla
    stz <zTemp05
    ldy #$06
SelectBlockTablesG_at0:
    asl a
    rol <zTemp05
    dey
    bne SelectBlockTablesG_at0
    clc
    adc #<(StageBlockTiles+$0000)
    sta <zTemp04
    lda <zTemp05
    adc #>(StageBlockTiles+$0000)
    sta <zTemp05
    rts

; @original SelectBlockTablesH 6F:A80F
; WHAT IT DOES: Selects the tile block's two tables for the block index in A: zTemp0C the first
; table's entry, zTemp04 the second's, for the stage whose overlay this is.
; HOW: select_block_tables, with this stage's tables at $B02C and $A9EC.
; The tables are RAM the stage builds (MISSING STATE StageBlockTiles, the original's $A9EC of bank $6F): the first table (8 bytes a block: the bitmap
; for BitmapBitShifted) at +$0640, the second (64 bytes a block) at +$0000; the pointers are native addresses of that state, so any caller
; reads them with its own data bank.
; Entry: A the block index. Exit: A the second pointer's high byte, N Z C V from its add, Y 0, X kept.
; Clobbers zTemp0C, zTemp0D, zTemp04 and zTemp05.
SelectBlockTablesH:
.a8
.i8
    pha
    stz <zTemp0D
    asl a
    rol <zTemp0D
    asl a
    rol <zTemp0D
    asl a
    rol <zTemp0D
    clc
    adc #<(StageBlockTiles+$0640)
    sta <zTemp0C
    lda <zTemp0D
    adc #>(StageBlockTiles+$0640)
    sta <zTemp0D
    pla
    stz <zTemp05
    ldy #$06
SelectBlockTablesH_at0:
    asl a
    rol <zTemp05
    dey
    bne SelectBlockTablesH_at0
    clc
    adc #<(StageBlockTiles+$0000)
    sta <zTemp04
    lda <zTemp05
    adc #>(StageBlockTiles+$0000)
    sta <zTemp05
    rts

; @original SelectBlockTablesI 6F:A80F
; WHAT IT DOES: Selects the tile block's two tables for the block index in A: zTemp0C the first
; table's entry, zTemp04 the second's, for the stage whose overlay this is.
; HOW: select_block_tables, with this stage's tables at $B6AC and $A9EC.
; The tables are RAM the stage builds (MISSING STATE StageBlockTiles, the original's $A9EC of bank $6F): the first table (8 bytes a block: the bitmap
; for BitmapBitShifted) at +$0CC0, the second (64 bytes a block) at +$0000; the pointers are native addresses of that state, so any caller
; reads them with its own data bank.
; Entry: A the block index. Exit: A the second pointer's high byte, N Z C V from its add, Y 0, X kept.
; Clobbers zTemp0C, zTemp0D, zTemp04 and zTemp05.
SelectBlockTablesI:
.a8
.i8
    pha
    stz <zTemp0D
    asl a
    rol <zTemp0D
    asl a
    rol <zTemp0D
    asl a
    rol <zTemp0D
    clc
    adc #<(StageBlockTiles+$0CC0)
    sta <zTemp0C
    lda <zTemp0D
    adc #>(StageBlockTiles+$0CC0)
    sta <zTemp0D
    pla
    stz <zTemp05
    ldy #$06
SelectBlockTablesI_at0:
    asl a
    rol <zTemp05
    dey
    bne SelectBlockTablesI_at0
    clc
    adc #<(StageBlockTiles+$0000)
    sta <zTemp04
    lda <zTemp05
    adc #>(StageBlockTiles+$0000)
    sta <zTemp05
    rts

; @original SelectBlockTablesJ 6F:A80F
; WHAT IT DOES: Selects the tile block's two tables for the block index in A: zTemp0C the first
; table's entry, zTemp04 the second's, for the stage whose overlay this is.
; HOW: select_block_tables, with this stage's tables at $B4EC and $A9EC.
; The tables are RAM the stage builds (MISSING STATE StageBlockTiles, the original's $A9EC of bank $6F): the first table (8 bytes a block: the bitmap
; for BitmapBitShifted) at +$0B00, the second (64 bytes a block) at +$0000; the pointers are native addresses of that state, so any caller
; reads them with its own data bank.
; Entry: A the block index. Exit: A the second pointer's high byte, N Z C V from its add, Y 0, X kept.
; Clobbers zTemp0C, zTemp0D, zTemp04 and zTemp05.
SelectBlockTablesJ:
.a8
.i8
    pha
    stz <zTemp0D
    asl a
    rol <zTemp0D
    asl a
    rol <zTemp0D
    asl a
    rol <zTemp0D
    clc
    adc #<(StageBlockTiles+$0B00)
    sta <zTemp0C
    lda <zTemp0D
    adc #>(StageBlockTiles+$0B00)
    sta <zTemp0D
    pla
    stz <zTemp05
    ldy #$06
SelectBlockTablesJ_at0:
    asl a
    rol <zTemp05
    dey
    bne SelectBlockTablesJ_at0
    clc
    adc #<(StageBlockTiles+$0000)
    sta <zTemp04
    lda <zTemp05
    adc #>(StageBlockTiles+$0000)
    sta <zTemp05
    rts

; @original SelectBlockTablesK 6F:A80F
; WHAT IT DOES: Selects the tile block's two tables for the block index in A: zTemp0C the first
; table's entry, zTemp04 the second's, for the stage whose overlay this is.
; HOW: select_block_tables, with this stage's tables at $B2EC and $A9EC.
; The tables are RAM the stage builds (MISSING STATE StageBlockTiles, the original's $A9EC of bank $6F): the first table (8 bytes a block: the bitmap
; for BitmapBitShifted) at +$0900, the second (64 bytes a block) at +$0000; the pointers are native addresses of that state, so any caller
; reads them with its own data bank.
; Entry: A the block index. Exit: A the second pointer's high byte, N Z C V from its add, Y 0, X kept.
; Clobbers zTemp0C, zTemp0D, zTemp04 and zTemp05.
SelectBlockTablesK:
.a8
.i8
    pha
    stz <zTemp0D
    asl a
    rol <zTemp0D
    asl a
    rol <zTemp0D
    asl a
    rol <zTemp0D
    clc
    adc #<(StageBlockTiles+$0900)
    sta <zTemp0C
    lda <zTemp0D
    adc #>(StageBlockTiles+$0900)
    sta <zTemp0D
    pla
    stz <zTemp05
    ldy #$06
SelectBlockTablesK_at0:
    asl a
    rol <zTemp05
    dey
    bne SelectBlockTablesK_at0
    clc
    adc #<(StageBlockTiles+$0000)
    sta <zTemp04
    lda <zTemp05
    adc #>(StageBlockTiles+$0000)
    sta <zTemp05
    rts

; @original SelectBlockTablesL 6F:AB9F
; WHAT IT DOES: Selects the tile block's two tables for the block index in A: zTemp0C the first
; table's entry, zTemp04 the second's, for the stage whose overlay this is.
; HOW: select_block_tables, with this stage's tables at $B03C and $AD7C.
; The tables are RAM the stage builds (MISSING STATE StageBlockTiles, the original's $A9EC of bank $6F): the first table (8 bytes a block: the bitmap
; for BitmapBitShifted) at +$0650, the second (64 bytes a block) at +$0390; the pointers are native addresses of that state, so any caller
; reads them with its own data bank.
; Entry: A the block index. Exit: A the second pointer's high byte, N Z C V from its add, Y 0, X kept.
; Clobbers zTemp0C, zTemp0D, zTemp04 and zTemp05.
SelectBlockTablesL:
.a8
.i8
    pha
    stz <zTemp0D
    asl a
    rol <zTemp0D
    asl a
    rol <zTemp0D
    asl a
    rol <zTemp0D
    clc
    adc #<(StageBlockTiles+$0650)
    sta <zTemp0C
    lda <zTemp0D
    adc #>(StageBlockTiles+$0650)
    sta <zTemp0D
    pla
    stz <zTemp05
    ldy #$06
SelectBlockTablesL_at0:
    asl a
    rol <zTemp05
    dey
    bne SelectBlockTablesL_at0
    clc
    adc #<(StageBlockTiles+$0390)
    sta <zTemp04
    lda <zTemp05
    adc #>(StageBlockTiles+$0390)
    sta <zTemp05
    rts

; @original SelectBlockTablesM 6F:A80F
; WHAT IT DOES: Selects the tile block's two tables for the block index in A: zTemp0C the first
; table's entry, zTemp04 the second's, for the stage whose overlay this is.
; HOW: select_block_tables, with this stage's tables at $B5EC and $A9EC.
; The tables are RAM the stage builds (MISSING STATE StageBlockTiles, the original's $A9EC of bank $6F): the first table (8 bytes a block: the bitmap
; for BitmapBitShifted) at +$0C00, the second (64 bytes a block) at +$0000; the pointers are native addresses of that state, so any caller
; reads them with its own data bank.
; Entry: A the block index. Exit: A the second pointer's high byte, N Z C V from its add, Y 0, X kept.
; Clobbers zTemp0C, zTemp0D, zTemp04 and zTemp05.
SelectBlockTablesM:
.a8
.i8
    pha
    stz <zTemp0D
    asl a
    rol <zTemp0D
    asl a
    rol <zTemp0D
    asl a
    rol <zTemp0D
    clc
    adc #<(StageBlockTiles+$0C00)
    sta <zTemp0C
    lda <zTemp0D
    adc #>(StageBlockTiles+$0C00)
    sta <zTemp0D
    pla
    stz <zTemp05
    ldy #$06
SelectBlockTablesM_at0:
    asl a
    rol <zTemp05
    dey
    bne SelectBlockTablesM_at0
    clc
    adc #<(StageBlockTiles+$0000)
    sta <zTemp04
    lda <zTemp05
    adc #>(StageBlockTiles+$0000)
    sta <zTemp05
    rts

; @original SelectBlockTablesN 6F:AB98
; WHAT IT DOES: Selects the tile block's two tables for the block index in A: zTemp0C the first
; table's entry, zTemp04 the second's, for the stage whose overlay this is.
; HOW: select_block_tables, with this stage's tables at $AEF5 and $AD75.
; The tables are RAM the stage builds (MISSING STATE StageBlockTiles, the original's $A9EC of bank $6F): the first table (8 bytes a block: the bitmap
; for BitmapBitShifted) at +$0509, the second (64 bytes a block) at +$0389; the pointers are native addresses of that state, so any caller
; reads them with its own data bank.
; Entry: A the block index. Exit: A the second pointer's high byte, N Z C V from its add, Y 0, X kept.
; Clobbers zTemp0C, zTemp0D, zTemp04 and zTemp05.
SelectBlockTablesN:
.a8
.i8
    pha
    stz <zTemp0D
    asl a
    rol <zTemp0D
    asl a
    rol <zTemp0D
    asl a
    rol <zTemp0D
    clc
    adc #<(StageBlockTiles+$0509)
    sta <zTemp0C
    lda <zTemp0D
    adc #>(StageBlockTiles+$0509)
    sta <zTemp0D
    pla
    stz <zTemp05
    ldy #$06
SelectBlockTablesN_at0:
    asl a
    rol <zTemp05
    dey
    bne SelectBlockTablesN_at0
    clc
    adc #<(StageBlockTiles+$0389)
    sta <zTemp04
    lda <zTemp05
    adc #>(StageBlockTiles+$0389)
    sta <zTemp05
    rts

; @original SelectBlockTablesO 6F:A80F
; WHAT IT DOES: Selects the tile block's two tables for the block index in A: zTemp0C the first
; table's entry, zTemp04 the second's, for the stage whose overlay this is.
; HOW: select_block_tables, with this stage's tables at $B1EC and $A9EC.
; The tables are RAM the stage builds (MISSING STATE StageBlockTiles, the original's $A9EC of bank $6F): the first table (8 bytes a block: the bitmap
; for BitmapBitShifted) at +$0800, the second (64 bytes a block) at +$0000; the pointers are native addresses of that state, so any caller
; reads them with its own data bank.
; Entry: A the block index. Exit: A the second pointer's high byte, N Z C V from its add, Y 0, X kept.
; Clobbers zTemp0C, zTemp0D, zTemp04 and zTemp05.
SelectBlockTablesO:
.a8
.i8
    pha
    stz <zTemp0D
    asl a
    rol <zTemp0D
    asl a
    rol <zTemp0D
    asl a
    rol <zTemp0D
    clc
    adc #<(StageBlockTiles+$0800)
    sta <zTemp0C
    lda <zTemp0D
    adc #>(StageBlockTiles+$0800)
    sta <zTemp0D
    pla
    stz <zTemp05
    ldy #$06
SelectBlockTablesO_at0:
    asl a
    rol <zTemp05
    dey
    bne SelectBlockTablesO_at0
    clc
    adc #<(StageBlockTiles+$0000)
    sta <zTemp04
    lda <zTemp05
    adc #>(StageBlockTiles+$0000)
    sta <zTemp05
    rts

; @original SelectBlockTablesP 6F:A80F
; WHAT IT DOES: Selects the tile block's two tables for the block index in A: zTemp0C the first
; table's entry, zTemp04 the second's, for the stage whose overlay this is.
; HOW: select_block_tables, with this stage's tables at $AC6C and $A9EC.
; The tables are RAM the stage builds (MISSING STATE StageBlockTiles, the original's $A9EC of bank $6F): the first table (8 bytes a block: the bitmap
; for BitmapBitShifted) at +$0280, the second (64 bytes a block) at +$0000; the pointers are native addresses of that state, so any caller
; reads them with its own data bank.
; Entry: A the block index. Exit: A the second pointer's high byte, N Z C V from its add, Y 0, X kept.
; Clobbers zTemp0C, zTemp0D, zTemp04 and zTemp05.
SelectBlockTablesP:
.a8
.i8
    pha
    stz <zTemp0D
    asl a
    rol <zTemp0D
    asl a
    rol <zTemp0D
    asl a
    rol <zTemp0D
    clc
    adc #<(StageBlockTiles+$0280)
    sta <zTemp0C
    lda <zTemp0D
    adc #>(StageBlockTiles+$0280)
    sta <zTemp0D
    pla
    stz <zTemp05
    ldy #$06
SelectBlockTablesP_at0:
    asl a
    rol <zTemp05
    dey
    bne SelectBlockTablesP_at0
    clc
    adc #<(StageBlockTiles+$0000)
    sta <zTemp04
    lda <zTemp05
    adc #>(StageBlockTiles+$0000)
    sta <zTemp05
    rts
