; The terrain read, written fresh for the SNES from asm/rondo/object/terrain.s's TerrainTileRead (the copy Stage 0
; runs, in its overlay at 6B:967F), with the stage overlay's vector to it. The original asks the PC Engine's VDC
; for the background table's word at the point; the port keeps its own copy of that table in BW-RAM (TerrainMap, written by the
; room draws: snes/native/rooms.s), and reads the attribute pages from the original's list buffer $7D00-$7FFF, which the game's own
; ExpandStageLists builds at the section's start (TerrainList = SaveBuffer, the state map's place for those bytes). The rest is the
; original's logic, converted.
; Conventions: snes/game/player_input.s's head.
;
;   TerrainMap    $42:4000  4,096 words: the 64 by 64 background table, word = palette << 12 | tile (not in state.map: the original keeps it in VRAM)
;   TerrainList   SaveBuffer  768 bytes: the original's $7D00-$7FFF (state.map)

.p816
.include "state.inc"

.export StageVec8006_050D, TerrainTileRead, TerrainMap, TerrainList
.export TerrainLookup
.export TerrainLookupAlt
.export TerrainLookupB
.export TerrainLookupAltB
.export TerrainLookupC
.export TerrainLookupAltC
.export TerrainLookupD
.export TerrainLookupAltD
.export TerrainLookupE
.export TerrainLookupAltE
.export TerrainLookupF
.export TerrainLookupAltF
.export TerrainLookupG
.export TerrainLookupAltG
.export TerrainLookupH
.export TerrainLookupAltH
.export TerrainLookupI
.export TerrainLookupAltI
.export TerrainTileHandler
.export TileStepC
.export TileRowA
.export TileRowB
.export TileHalfStepA
.export TileHalfStepB
.export TileNudgeA
.export TileStepD
.export TileRowC
.export TileRowD
.export TileStepTwice
.export TileRowOffset
.export TileStepOffset
.export TileRowE
.export TileNudgeB
.export TileLift7
.export TileLift6
.export TileLift5
.export TileLift4
.export TileLift3
.export TileLift2
.export TileLift1

; BW-RAM bank $42 (snes/engine/ENGINE.md section 2; bank $41 is the engine's): the 8 KB table of the original's background words. The attribute pages
; are the original's list buffer $7D00-$7FFF, which ExpandStageLists (stage_lists.s) builds at the section's start: the state map's one place for those bytes
; (SaveBuffer, state.inc), so the read and the build use the same memory.
TerrainMap  = $424000
TerrainList = SaveBuffer

.segment "CODE"
.a8
.i8

; @original StageVec8006_050D 6B:8006
; WHAT IT DOES: The stage overlay's vector to the terrain read. HOW: A jump. Entry, exit: as TerrainTileRead.
StageVec8006_050D:
    .a8
    .i8
    jmp TerrainTileRead

; @original TerrainTileRead 6B:967F
; WHAT IT DOES: Says what the map holds at a point: the attribute of the background tile there, 0 if its page
; has none; attributes $80-$9B go to the stage's handlers (slopes and steps; none in Stage 0's recordings).
; HOW: The point plus the scroll (ScrollX, ScrollY: words) gives the tile's place in the 64 by 64 table and the
; pixel within it (zTemp00 across, zTemp02 down); the table's word from TerrainMap (where the original reads
; VRAM through the VDC); its high bits pick a page of TerrainList (the original's $7D00 + page bytes) and its
; low byte the attribute there, through zTemp08-09 as the original leaves them. The flags the original's
; adds leave (C and V) are kept across the port's own index arithmetic with PHP and PLP. 16-bit: the two adds of point + scroll (one 16-bit add each),
; the 512-pixel wrap, the tile word number, and the pointer into TerrainList (zTemp08-09 as one word). C is made clear where the original's last add leaves it clear;
; Z of the 16-bit runs is dead (every run ends in an 8-bit load); V is read by nothing in the original.
; Entry: zTemp00-01 X, zTemp02-03 Y. Exit: A the answer, zTemp00 the column, zTemp02 the row; Y the page
; index; X kept. Clobbers zTemp04-09.
; @proof replaces VecSelectVramReadAddress VecSelectVramData: the original's VDC read (their one base RAM write is
; zVdcReg, not state on the SNES); every recorded call proved by tools/snes/logic/terraincheck.py.
TerrainTileRead:
    .a8
    .i8
    rep #$20
    .a16
    lda <zTemp00
    clc
    adc ScrollX
    and #$01FF                  ; the point's place across the 512-pixel table
    sta <zTemp04
    lsr a
    lsr a
    lsr a
    and #$003F
    sta <zTemp08                ; the tile column (zTemp08 is free until the table's word is read)
    lda <zTemp02
    clc
    adc ScrollY
    and #$01FF
    sta <zTemp06
    sep #$20
    .a8
    lda <zTemp06
    and #$07
    sta <zTemp02
    lda <zTemp04
    and #$07
    sta <zTemp00
    rep #$20
    .a16
    lda <zTemp06
    asl a
    asl a
    asl a
    and #$0FC0
    ora <zTemp08
    sta <zTemp05                ; the table's word number: row * 64 + column; zTemp05 its low byte,
    sta <zTemp06                ; zTemp06-07 the word as the original leaves them
    clc                         ; C as the original's last add leaves it
    phx
    php
    rep #$10
    .i16
    asl a
    tax
    lda f:TerrainMap,x
    sep #$30
    .a8
    .i8
    sta <zTemp08
    xba
    and #$07
    sta <zTemp09
    tay
    plp                         ; (the PHP above was made with M clear: C is what it restores)
    sep #$20
    .a8
    plx
    phx                         ; the page by the word's high bits (the original's SaveBuffer,y)
    tyx
    lda f:TerrainList,x
    plx
    ora #$00                    ; N and Z from the page again (PLX took them)
    bmi @none
    clc                         ; the original's adc #0 on zTemp08 leaves C clear
    phx
    tyx
    lda f:TerrainList,x
    plx
    adc #$7D
    sta <zTemp09                ; zTemp08-09 the original's pointer
    phx                         ; the original's LDA (zTemp08): TerrainList + pointer - $7D00
    php
    rep #$30
    .a16
    .i16
    lda <zTemp08
    sec
    sbc #$7D00
    tax
    sep #$20
    .a8
    lda f:TerrainList,x
    sep #$10
    .i8
    plp
    plx
    ora #$00                    ; N and Z from the attribute; C the add's, as the original
    bmi @handler
    rts
@none:
    lda #$00
@done:
    rts
@handler:
    cmp #$9C
    bcs @done
    JUMP TerrainTileHandler; the stage's handlers for $80-$9B (pending.d/terrain.inc)
; @original TerrainLookup 6B:95AB
; WHAT IT DOES: Reads the terrain at the four columns of a probe around an object: the
; attribute, and how far into the tile, for each. A column marked as absent reads as nothing.
; HOW: The probe table gives each column's offsets from the object, and TerrainTileRead 16-bit runs (rep #$20 / sep #$20): zTemp0C, OBJ_X, zTemp00, OBJ_Y, zTemp02.
; reads there. Answers go to TileHit, TileDepthX and TileDepthY.
; Entry: A probe, X object. Exit: A 4, N 0, Z 1, C 1, Y 16, X kept, V from the last column's
; read or add. Clobbers zTemp00-0D.
; @disc load scene 5 0 19 21
; @disc ptrs TerrainProbes 71:CBE0 10
; @disc bytes TerrainProbeData 71:CBF4 160
; ABOUT THE PORT: the probe table's words are native addresses of this file's copy of the probe data; the words of a slot (OBJ_X, OBJ_Y) are read with X doubled
; (saved on the stack for the column, X given back before the terrain read); the original's TerrainTileRead is this file's.
TerrainLookup:
    .a8
    .i8
    asl a
    tay
    rep #$20
    .a16
    lda TerrainProbes,y
    sta <zTemp0C
    sep #$20
    .a8
    ldy #$00
    sty <zTemp0A
    txa                         ; X the slot doubled for the words, back at the end
    asl a
    tax
TerrainLookup_at1:
    iny                         ; the column's high offset byte: $80 marks the column absent
    lda (<zTemp0C),y
    dey
    cmp #$80
    beq TerrainLookup_at0
    rep #$20
    .a16
    lda (<zTemp0C),y            ; the probe's X offset word
    clc
    adc OBJ_X,x
    sta <zTemp00
    iny
    iny
    lda (<zTemp0C),y            ; the probe's Y offset word
    clc
    adc OBJ_Y,x
    sta <zTemp02
    iny
    iny
    sep #$20
    .a8
    phy
    jsr TerrainTileRead
TerrainLookup_at2:
    ldy <zTemp0A
    sta TileHit,y
    lda <zTemp00
    sta TileDepthX,y
    lda <zTemp02
    sta TileDepthY,y
    inc <zTemp0A
    ply
    lda <zTemp0A
    cmp #$04
    bne TerrainLookup_at1
    txa                         ; the slot back; A 4, N 0, Z 1, C 1 from the compare
    lsr a
    tax
    lda <zTemp0A
    cmp #$04
    rts
TerrainLookup_at0:
    iny
    iny
    iny
    iny
    phy
    stz <zTemp00
    stz <zTemp02
    lda #$00
    bra TerrainLookup_at2


; @original TerrainLookupAlt 6B:960B
; WHAT IT DOES: TerrainLookup, then a second look at each column that found floor: eight
; pixels above it, and if that too is solid the floor bits come off the column's answer.
; HOW: The same probe's offsets. The second add at $9657 goes back into the low byte of Y, 16-bit runs (rep #$20 / sep #$20): zTemp0C, OBJ_X, zTemp00, OBJ_Y, zTemp02.
; as the original has it, not the high.
; Entry and exit: as TerrainLookup.
TerrainLookupAlt:
    .a8
    .i8
    pha
    jsr TerrainLookup
    pla
    asl a
    tay
    rep #$20
    .a16
    lda TerrainProbes,y
    sta <zTemp0C
    sep #$20
    .a8
    ldy #$00
    sty <zTemp0A
    txa                         ; X the slot doubled for the words, back at the end
    asl a
    tax
TerrainLookupAlt_at2:
    phy
    ldy <zTemp0A
    lda TileHit,y
    ply
    and #$A1
    bmi TerrainLookupAlt_at0
    beq TerrainLookupAlt_at0
    rep #$20
    .a16
    lda (<zTemp0C),y            ; the probe's X offset word
    clc
    adc OBJ_X,x
    sta <zTemp00
    iny
    iny
    lda (<zTemp0C),y            ; the probe's Y offset word
    clc
    adc OBJ_Y,x
    sta <zTemp02
    iny
    iny
    sep #$20
    .a8
    lda #$F8
    clc
    adc <zTemp02
    sta <zTemp02
    lda #$FF
    adc <zTemp02
    sta <zTemp02
    phy
    jsr TerrainTileRead
    ldy <zTemp0A
    and #$01
    beq TerrainLookupAlt_at1
    ldy <zTemp0A
    lda TileHit,y
    and #$5E
    sta TileHit,y
TerrainLookupAlt_at1:
    ply
TerrainLookupAlt_at3:
    inc <zTemp0A
    lda <zTemp0A
    cmp #$04
    bne TerrainLookupAlt_at2
    txa                         ; the slot back; A 4, N 0, Z 1, C 1 from the compare
    lsr a
    tax
    lda <zTemp0A
    cmp #$04
    rts
TerrainLookupAlt_at0:
    iny
    iny
    iny
    iny
    bra TerrainLookupAlt_at3


; @original TerrainLookupB 6B:95AB
; WHAT IT DOES: Reads the terrain at the four columns of a probe around an object: the
; attribute, and how far into the tile, for each. A column marked as absent reads as nothing.
; HOW: The probe table gives each column's offsets from the object, and TerrainTileRead 16-bit runs (rep #$20 / sep #$20): zTemp0C, OBJ_X, zTemp00, OBJ_Y, zTemp02.
; reads there. Answers go to TileHit, TileDepthX and TileDepthY.
; The same code as TerrainLookup; this overlay's probe table is at $C11F.
; Entry: A probe, X object. Exit: A 4, N 0, Z 1, C 1, Y 16, X kept, V from the last column's
; read or add. Clobbers zTemp00-0D.
; @disc load scene 5 0 16 18
; @disc ptrs TerrainProbesB 71:C11F 14
; @disc bytes TerrainProbeDataB 71:C13B 224
; ABOUT THE PORT: the probe table's words are native addresses of this file's copy of the probe data; the words of a slot (OBJ_X, OBJ_Y) are read with X doubled
; (saved on the stack for the column, X given back before the terrain read); the original's TerrainTileRead is this file's.
TerrainLookupB:
    .a8
    .i8
    asl a
    tay
    rep #$20
    .a16
    lda TerrainProbesB,y
    sta <zTemp0C
    sep #$20
    .a8
    ldy #$00
    sty <zTemp0A
    txa                         ; X the slot doubled for the words, back at the end
    asl a
    tax
TerrainLookupB_at1:
    iny                         ; the column's high offset byte: $80 marks the column absent
    lda (<zTemp0C),y
    dey
    cmp #$80
    beq TerrainLookupB_at0
    rep #$20
    .a16
    lda (<zTemp0C),y            ; the probe's X offset word
    clc
    adc OBJ_X,x
    sta <zTemp00
    iny
    iny
    lda (<zTemp0C),y            ; the probe's Y offset word
    clc
    adc OBJ_Y,x
    sta <zTemp02
    iny
    iny
    sep #$20
    .a8
    phy
    jsr TerrainTileRead
TerrainLookupB_at2:
    ldy <zTemp0A
    sta TileHit,y
    lda <zTemp00
    sta TileDepthX,y
    lda <zTemp02
    sta TileDepthY,y
    inc <zTemp0A
    ply
    lda <zTemp0A
    cmp #$04
    bne TerrainLookupB_at1
    txa                         ; the slot back; A 4, N 0, Z 1, C 1 from the compare
    lsr a
    tax
    lda <zTemp0A
    cmp #$04
    rts
TerrainLookupB_at0:
    iny
    iny
    iny
    iny
    phy
    stz <zTemp00
    stz <zTemp02
    lda #$00
    bra TerrainLookupB_at2


; @original TerrainLookupAltB 6B:960B
; WHAT IT DOES: TerrainLookupB, then a second look at each column that found floor: eight
; pixels above it, and if that too is solid the floor bits come off the column's answer.
; HOW: The same probe's offsets. The second add at $9657 goes back into the low byte of Y, 16-bit runs (rep #$20 / sep #$20): zTemp0C, OBJ_X, zTemp00, OBJ_Y, zTemp02.
; as the original has it, not the high.
; The same code as TerrainLookupAlt; this overlay's probe table is at $C11F.
; Entry and exit: as TerrainLookupB.
TerrainLookupAltB:
    .a8
    .i8
    pha
    jsr TerrainLookupB
    pla
    asl a
    tay
    rep #$20
    .a16
    lda TerrainProbesB,y
    sta <zTemp0C
    sep #$20
    .a8
    ldy #$00
    sty <zTemp0A
    txa                         ; X the slot doubled for the words, back at the end
    asl a
    tax
TerrainLookupAltB_at2:
    phy
    ldy <zTemp0A
    lda TileHit,y
    ply
    and #$A1
    bmi TerrainLookupAltB_at0
    beq TerrainLookupAltB_at0
    rep #$20
    .a16
    lda (<zTemp0C),y            ; the probe's X offset word
    clc
    adc OBJ_X,x
    sta <zTemp00
    iny
    iny
    lda (<zTemp0C),y            ; the probe's Y offset word
    clc
    adc OBJ_Y,x
    sta <zTemp02
    iny
    iny
    sep #$20
    .a8
    lda #$F8
    clc
    adc <zTemp02
    sta <zTemp02
    lda #$FF
    adc <zTemp02
    sta <zTemp02
    phy
    jsr TerrainTileRead
    ldy <zTemp0A
    and #$01
    beq TerrainLookupAltB_at1
    ldy <zTemp0A
    lda TileHit,y
    and #$5E
    sta TileHit,y
TerrainLookupAltB_at1:
    ply
TerrainLookupAltB_at3:
    inc <zTemp0A
    lda <zTemp0A
    cmp #$04
    bne TerrainLookupAltB_at2
    txa                         ; the slot back; A 4, N 0, Z 1, C 1 from the compare
    lsr a
    tax
    lda <zTemp0A
    cmp #$04
    rts
TerrainLookupAltB_at0:
    iny
    iny
    iny
    iny
    bra TerrainLookupAltB_at3


; @original TerrainLookupC 6B:95AB
; WHAT IT DOES: Reads the terrain at the four columns of a probe around an object: the
; attribute, and how far into the tile, for each. A column marked as absent reads as nothing.
; HOW: The probe table gives each column's offsets from the object, and TerrainTileRead 16-bit runs (rep #$20 / sep #$20): zTemp0C, OBJ_X, zTemp00, OBJ_Y, zTemp02.
; reads there. Answers go to TileHit, TileDepthX and TileDepthY.
; The same code as TerrainLookup; this overlay's probe table is at $D9DE.
; Entry: A probe, X object. Exit: A 4, N 0, Z 1, C 1, Y 16, X kept, V from the last column's
; read or add. Clobbers zTemp00-0D.
; @disc load scene 5 0 28 30
; @disc ptrs TerrainProbesC 71:D9DE 14
; @disc bytes TerrainProbeDataC 71:D9FA 224
; ABOUT THE PORT: the probe table's words are native addresses of this file's copy of the probe data; the words of a slot (OBJ_X, OBJ_Y) are read with X doubled
; (saved on the stack for the column, X given back before the terrain read); the original's TerrainTileRead is this file's.
TerrainLookupC:
    .a8
    .i8
    asl a
    tay
    rep #$20
    .a16
    lda TerrainProbesC,y
    sta <zTemp0C
    sep #$20
    .a8
    ldy #$00
    sty <zTemp0A
    txa                         ; X the slot doubled for the words, back at the end
    asl a
    tax
TerrainLookupC_at1:
    iny                         ; the column's high offset byte: $80 marks the column absent
    lda (<zTemp0C),y
    dey
    cmp #$80
    beq TerrainLookupC_at0
    rep #$20
    .a16
    lda (<zTemp0C),y            ; the probe's X offset word
    clc
    adc OBJ_X,x
    sta <zTemp00
    iny
    iny
    lda (<zTemp0C),y            ; the probe's Y offset word
    clc
    adc OBJ_Y,x
    sta <zTemp02
    iny
    iny
    sep #$20
    .a8
    phy
    jsr TerrainTileRead
TerrainLookupC_at2:
    ldy <zTemp0A
    sta TileHit,y
    lda <zTemp00
    sta TileDepthX,y
    lda <zTemp02
    sta TileDepthY,y
    inc <zTemp0A
    ply
    lda <zTemp0A
    cmp #$04
    bne TerrainLookupC_at1
    txa                         ; the slot back; A 4, N 0, Z 1, C 1 from the compare
    lsr a
    tax
    lda <zTemp0A
    cmp #$04
    rts
TerrainLookupC_at0:
    iny
    iny
    iny
    iny
    phy
    stz <zTemp00
    stz <zTemp02
    lda #$00
    bra TerrainLookupC_at2


; @original TerrainLookupAltC 6B:960B
; WHAT IT DOES: TerrainLookupC, then a second look at each column that found floor: eight
; pixels above it, and if that too is solid the floor bits come off the column's answer.
; HOW: The same probe's offsets. The second add at $9657 goes back into the low byte of Y, 16-bit runs (rep #$20 / sep #$20): zTemp0C, OBJ_X, zTemp00, OBJ_Y, zTemp02.
; as the original has it, not the high.
; The same code as TerrainLookupAlt; this overlay's probe table is at $D9DE.
; Entry and exit: as TerrainLookupC.
TerrainLookupAltC:
    .a8
    .i8
    pha
    jsr TerrainLookupC
    pla
    asl a
    tay
    rep #$20
    .a16
    lda TerrainProbesC,y
    sta <zTemp0C
    sep #$20
    .a8
    ldy #$00
    sty <zTemp0A
    txa                         ; X the slot doubled for the words, back at the end
    asl a
    tax
TerrainLookupAltC_at2:
    phy
    ldy <zTemp0A
    lda TileHit,y
    ply
    and #$A1
    bmi TerrainLookupAltC_at0
    beq TerrainLookupAltC_at0
    rep #$20
    .a16
    lda (<zTemp0C),y            ; the probe's X offset word
    clc
    adc OBJ_X,x
    sta <zTemp00
    iny
    iny
    lda (<zTemp0C),y            ; the probe's Y offset word
    clc
    adc OBJ_Y,x
    sta <zTemp02
    iny
    iny
    sep #$20
    .a8
    lda #$F8
    clc
    adc <zTemp02
    sta <zTemp02
    lda #$FF
    adc <zTemp02
    sta <zTemp02
    phy
    jsr TerrainTileRead
    ldy <zTemp0A
    and #$01
    beq TerrainLookupAltC_at1
    ldy <zTemp0A
    lda TileHit,y
    and #$5E
    sta TileHit,y
TerrainLookupAltC_at1:
    ply
TerrainLookupAltC_at3:
    inc <zTemp0A
    lda <zTemp0A
    cmp #$04
    bne TerrainLookupAltC_at2
    txa                         ; the slot back; A 4, N 0, Z 1, C 1 from the compare
    lsr a
    tax
    lda <zTemp0A
    cmp #$04
    rts
TerrainLookupAltC_at0:
    iny
    iny
    iny
    iny
    bra TerrainLookupAltC_at3


; @original TerrainLookupD 6B:95AB
; WHAT IT DOES: Reads the terrain at the four columns of a probe around an object: the
; attribute, and how far into the tile, for each. A column marked as absent reads as nothing.
; HOW: The probe table gives each column's offsets from the object, and TerrainTileRead 16-bit runs (rep #$20 / sep #$20): zTemp0C, OBJ_X, zTemp00, OBJ_Y, zTemp02.
; reads there. Answers go to TileHit, TileDepthX and TileDepthY.
; The same code as TerrainLookup; this overlay's probe table is at $B547.
; Entry: A probe, X object. Exit: A 4, N 0, Z 1, C 1, Y 16, X kept, V from the last column's
; read or add. Clobbers zTemp00-0D.
; @disc load scene 5 0 34 36
; @disc ptrs TerrainProbesD 70:B547 12
; @disc bytes TerrainProbeDataD 70:B55F 192
; ABOUT THE PORT: the probe table's words are native addresses of this file's copy of the probe data; the words of a slot (OBJ_X, OBJ_Y) are read with X doubled
; (saved on the stack for the column, X given back before the terrain read); the original's TerrainTileRead is this file's.
TerrainLookupD:
    .a8
    .i8
    asl a
    tay
    rep #$20
    .a16
    lda TerrainProbesD,y
    sta <zTemp0C
    sep #$20
    .a8
    ldy #$00
    sty <zTemp0A
    txa                         ; X the slot doubled for the words, back at the end
    asl a
    tax
TerrainLookupD_at1:
    iny                         ; the column's high offset byte: $80 marks the column absent
    lda (<zTemp0C),y
    dey
    cmp #$80
    beq TerrainLookupD_at0
    rep #$20
    .a16
    lda (<zTemp0C),y            ; the probe's X offset word
    clc
    adc OBJ_X,x
    sta <zTemp00
    iny
    iny
    lda (<zTemp0C),y            ; the probe's Y offset word
    clc
    adc OBJ_Y,x
    sta <zTemp02
    iny
    iny
    sep #$20
    .a8
    phy
    jsr TerrainTileRead
TerrainLookupD_at2:
    ldy <zTemp0A
    sta TileHit,y
    lda <zTemp00
    sta TileDepthX,y
    lda <zTemp02
    sta TileDepthY,y
    inc <zTemp0A
    ply
    lda <zTemp0A
    cmp #$04
    bne TerrainLookupD_at1
    txa                         ; the slot back; A 4, N 0, Z 1, C 1 from the compare
    lsr a
    tax
    lda <zTemp0A
    cmp #$04
    rts
TerrainLookupD_at0:
    iny
    iny
    iny
    iny
    phy
    stz <zTemp00
    stz <zTemp02
    lda #$00
    bra TerrainLookupD_at2


; @original TerrainLookupAltD 6B:960B
; WHAT IT DOES: TerrainLookupD, then a second look at each column that found floor: eight
; pixels above it, and if that too is solid the floor bits come off the column's answer.
; HOW: The same probe's offsets. The second add at $9657 goes back into the low byte of Y, 16-bit runs (rep #$20 / sep #$20): zTemp0C, OBJ_X, zTemp00, OBJ_Y, zTemp02.
; as the original has it, not the high.
; The same code as TerrainLookupAlt; this overlay's probe table is at $B547.
; Entry and exit: as TerrainLookupD.
TerrainLookupAltD:
    .a8
    .i8
    pha
    jsr TerrainLookupD
    pla
    asl a
    tay
    rep #$20
    .a16
    lda TerrainProbesD,y
    sta <zTemp0C
    sep #$20
    .a8
    ldy #$00
    sty <zTemp0A
    txa                         ; X the slot doubled for the words, back at the end
    asl a
    tax
TerrainLookupAltD_at2:
    phy
    ldy <zTemp0A
    lda TileHit,y
    ply
    and #$A1
    bmi TerrainLookupAltD_at0
    beq TerrainLookupAltD_at0
    rep #$20
    .a16
    lda (<zTemp0C),y            ; the probe's X offset word
    clc
    adc OBJ_X,x
    sta <zTemp00
    iny
    iny
    lda (<zTemp0C),y            ; the probe's Y offset word
    clc
    adc OBJ_Y,x
    sta <zTemp02
    iny
    iny
    sep #$20
    .a8
    lda #$F8
    clc
    adc <zTemp02
    sta <zTemp02
    lda #$FF
    adc <zTemp02
    sta <zTemp02
    phy
    jsr TerrainTileRead
    ldy <zTemp0A
    and #$01
    beq TerrainLookupAltD_at1
    ldy <zTemp0A
    lda TileHit,y
    and #$5E
    sta TileHit,y
TerrainLookupAltD_at1:
    ply
TerrainLookupAltD_at3:
    inc <zTemp0A
    lda <zTemp0A
    cmp #$04
    bne TerrainLookupAltD_at2
    txa                         ; the slot back; A 4, N 0, Z 1, C 1 from the compare
    lsr a
    tax
    lda <zTemp0A
    cmp #$04
    rts
TerrainLookupAltD_at0:
    iny
    iny
    iny
    iny
    bra TerrainLookupAltD_at3


; @original TerrainLookupE 6B:95AB
; WHAT IT DOES: Reads the terrain at the four columns of a probe around an object: the
; attribute, and how far into the tile, for each. A column marked as absent reads as nothing.
; HOW: The probe table gives each column's offsets from the object, and TerrainTileRead 16-bit runs (rep #$20 / sep #$20): zTemp0C, OBJ_X, zTemp00, OBJ_Y, zTemp02.
; reads there. Answers go to TileHit, TileDepthX and TileDepthY.
; The same code as TerrainLookup; this overlay's probe table is at $BD92.
; Entry: A probe, X object. Exit: A 4, N 0, Z 1, C 1, Y 16, X kept, V from the last column's
; read or add. Clobbers zTemp00-0D.
; @disc load scene 5 0 40 42
; @disc ptrs TerrainProbesE 70:BD92 17
; @disc bytes TerrainProbeDataE 70:BDB4 272
; ABOUT THE PORT: the probe table's words are native addresses of this file's copy of the probe data; the words of a slot (OBJ_X, OBJ_Y) are read with X doubled
; (saved on the stack for the column, X given back before the terrain read); the original's TerrainTileRead is this file's.
TerrainLookupE:
    .a8
    .i8
    asl a
    tay
    rep #$20
    .a16
    lda TerrainProbesE,y
    sta <zTemp0C
    sep #$20
    .a8
    ldy #$00
    sty <zTemp0A
    txa                         ; X the slot doubled for the words, back at the end
    asl a
    tax
TerrainLookupE_at1:
    iny                         ; the column's high offset byte: $80 marks the column absent
    lda (<zTemp0C),y
    dey
    cmp #$80
    beq TerrainLookupE_at0
    rep #$20
    .a16
    lda (<zTemp0C),y            ; the probe's X offset word
    clc
    adc OBJ_X,x
    sta <zTemp00
    iny
    iny
    lda (<zTemp0C),y            ; the probe's Y offset word
    clc
    adc OBJ_Y,x
    sta <zTemp02
    iny
    iny
    sep #$20
    .a8
    phy
    jsr TerrainTileRead
TerrainLookupE_at2:
    ldy <zTemp0A
    sta TileHit,y
    lda <zTemp00
    sta TileDepthX,y
    lda <zTemp02
    sta TileDepthY,y
    inc <zTemp0A
    ply
    lda <zTemp0A
    cmp #$04
    bne TerrainLookupE_at1
    txa                         ; the slot back; A 4, N 0, Z 1, C 1 from the compare
    lsr a
    tax
    lda <zTemp0A
    cmp #$04
    rts
TerrainLookupE_at0:
    iny
    iny
    iny
    iny
    phy
    stz <zTemp00
    stz <zTemp02
    lda #$00
    bra TerrainLookupE_at2


; @original TerrainLookupAltE 6B:960B
; WHAT IT DOES: TerrainLookupE, then a second look at each column that found floor: eight
; pixels above it, and if that too is solid the floor bits come off the column's answer.
; HOW: The same probe's offsets. The second add at $9657 goes back into the low byte of Y, 16-bit runs (rep #$20 / sep #$20): zTemp0C, OBJ_X, zTemp00, OBJ_Y, zTemp02.
; as the original has it, not the high.
; The same code as TerrainLookupAlt; this overlay's probe table is at $BD92.
; Entry and exit: as TerrainLookupE.
TerrainLookupAltE:
    .a8
    .i8
    pha
    jsr TerrainLookupE
    pla
    asl a
    tay
    rep #$20
    .a16
    lda TerrainProbesE,y
    sta <zTemp0C
    sep #$20
    .a8
    ldy #$00
    sty <zTemp0A
    txa                         ; X the slot doubled for the words, back at the end
    asl a
    tax
TerrainLookupAltE_at2:
    phy
    ldy <zTemp0A
    lda TileHit,y
    ply
    and #$A1
    bmi TerrainLookupAltE_at0
    beq TerrainLookupAltE_at0
    rep #$20
    .a16
    lda (<zTemp0C),y            ; the probe's X offset word
    clc
    adc OBJ_X,x
    sta <zTemp00
    iny
    iny
    lda (<zTemp0C),y            ; the probe's Y offset word
    clc
    adc OBJ_Y,x
    sta <zTemp02
    iny
    iny
    sep #$20
    .a8
    lda #$F8
    clc
    adc <zTemp02
    sta <zTemp02
    lda #$FF
    adc <zTemp02
    sta <zTemp02
    phy
    jsr TerrainTileRead
    ldy <zTemp0A
    and #$01
    beq TerrainLookupAltE_at1
    ldy <zTemp0A
    lda TileHit,y
    and #$5E
    sta TileHit,y
TerrainLookupAltE_at1:
    ply
TerrainLookupAltE_at3:
    inc <zTemp0A
    lda <zTemp0A
    cmp #$04
    bne TerrainLookupAltE_at2
    txa                         ; the slot back; A 4, N 0, Z 1, C 1 from the compare
    lsr a
    tax
    lda <zTemp0A
    cmp #$04
    rts
TerrainLookupAltE_at0:
    iny
    iny
    iny
    iny
    bra TerrainLookupAltE_at3


; @original TerrainLookupF 6B:95AB
; WHAT IT DOES: Reads the terrain at the four columns of a probe around an object: the
; attribute, and how far into the tile, for each. A column marked as absent reads as nothing.
; HOW: The probe table gives each column's offsets from the object, and TerrainTileRead 16-bit runs (rep #$20 / sep #$20): zTemp0C, OBJ_X, zTemp00, OBJ_Y, zTemp02.
; reads there. Answers go to TileHit, TileDepthX and TileDepthY.
; The same code as TerrainLookup; this overlay's probe table is at $D658.
; Entry: A probe, X object. Exit: A 4, N 0, Z 1, C 1, Y 16, X kept, V from the last column's
; read or add. Clobbers zTemp00-0D.
; @disc load scene 5 0 46 48
; @disc ptrs TerrainProbesF 71:D658 14
; @disc bytes TerrainProbeDataF 71:D674 224
; ABOUT THE PORT: the probe table's words are native addresses of this file's copy of the probe data; the words of a slot (OBJ_X, OBJ_Y) are read with X doubled
; (saved on the stack for the column, X given back before the terrain read); the original's TerrainTileRead is this file's.
TerrainLookupF:
    .a8
    .i8
    asl a
    tay
    rep #$20
    .a16
    lda TerrainProbesF,y
    sta <zTemp0C
    sep #$20
    .a8
    ldy #$00
    sty <zTemp0A
    txa                         ; X the slot doubled for the words, back at the end
    asl a
    tax
TerrainLookupF_at1:
    iny                         ; the column's high offset byte: $80 marks the column absent
    lda (<zTemp0C),y
    dey
    cmp #$80
    beq TerrainLookupF_at0
    rep #$20
    .a16
    lda (<zTemp0C),y            ; the probe's X offset word
    clc
    adc OBJ_X,x
    sta <zTemp00
    iny
    iny
    lda (<zTemp0C),y            ; the probe's Y offset word
    clc
    adc OBJ_Y,x
    sta <zTemp02
    iny
    iny
    sep #$20
    .a8
    phy
    jsr TerrainTileRead
TerrainLookupF_at2:
    ldy <zTemp0A
    sta TileHit,y
    lda <zTemp00
    sta TileDepthX,y
    lda <zTemp02
    sta TileDepthY,y
    inc <zTemp0A
    ply
    lda <zTemp0A
    cmp #$04
    bne TerrainLookupF_at1
    txa                         ; the slot back; A 4, N 0, Z 1, C 1 from the compare
    lsr a
    tax
    lda <zTemp0A
    cmp #$04
    rts
TerrainLookupF_at0:
    iny
    iny
    iny
    iny
    phy
    stz <zTemp00
    stz <zTemp02
    lda #$00
    bra TerrainLookupF_at2


; @original TerrainLookupAltF 6B:960B
; WHAT IT DOES: TerrainLookupF, then a second look at each column that found floor: eight
; pixels above it, and if that too is solid the floor bits come off the column's answer.
; HOW: The same probe's offsets. The second add at $9657 goes back into the low byte of Y, 16-bit runs (rep #$20 / sep #$20): zTemp0C, OBJ_X, zTemp00, OBJ_Y, zTemp02.
; as the original has it, not the high.
; The same code as TerrainLookupAlt; this overlay's probe table is at $D658.
; Entry and exit: as TerrainLookupF.
TerrainLookupAltF:
    .a8
    .i8
    pha
    jsr TerrainLookupF
    pla
    asl a
    tay
    rep #$20
    .a16
    lda TerrainProbesF,y
    sta <zTemp0C
    sep #$20
    .a8
    ldy #$00
    sty <zTemp0A
    txa                         ; X the slot doubled for the words, back at the end
    asl a
    tax
TerrainLookupAltF_at2:
    phy
    ldy <zTemp0A
    lda TileHit,y
    ply
    and #$A1
    bmi TerrainLookupAltF_at0
    beq TerrainLookupAltF_at0
    rep #$20
    .a16
    lda (<zTemp0C),y            ; the probe's X offset word
    clc
    adc OBJ_X,x
    sta <zTemp00
    iny
    iny
    lda (<zTemp0C),y            ; the probe's Y offset word
    clc
    adc OBJ_Y,x
    sta <zTemp02
    iny
    iny
    sep #$20
    .a8
    lda #$F8
    clc
    adc <zTemp02
    sta <zTemp02
    lda #$FF
    adc <zTemp02
    sta <zTemp02
    phy
    jsr TerrainTileRead
    ldy <zTemp0A
    and #$01
    beq TerrainLookupAltF_at1
    ldy <zTemp0A
    lda TileHit,y
    and #$5E
    sta TileHit,y
TerrainLookupAltF_at1:
    ply
TerrainLookupAltF_at3:
    inc <zTemp0A
    lda <zTemp0A
    cmp #$04
    bne TerrainLookupAltF_at2
    txa                         ; the slot back; A 4, N 0, Z 1, C 1 from the compare
    lsr a
    tax
    lda <zTemp0A
    cmp #$04
    rts
TerrainLookupAltF_at0:
    iny
    iny
    iny
    iny
    bra TerrainLookupAltF_at3


; @original TerrainLookupG 6B:95AB
; WHAT IT DOES: Reads the terrain at the four columns of a probe around an object: the
; attribute, and how far into the tile, for each. A column marked as absent reads as nothing.
; HOW: The probe table gives each column's offsets from the object, and TerrainTileRead 16-bit runs (rep #$20 / sep #$20): zTemp0C, OBJ_X, zTemp00, OBJ_Y, zTemp02.
; reads there. Answers go to TileHit, TileDepthX and TileDepthY.
; The same code as TerrainLookup; this overlay's probe table is at $D771.
; Entry: A probe, X object. Exit: A 4, N 0, Z 1, C 1, Y 16, X kept, V from the last column's
; read or add. Clobbers zTemp00-0D.
; @disc load scene 5 0 52 54
; @disc ptrs TerrainProbesG 71:D771 14
; @disc bytes TerrainProbeDataG 71:D78D 224
; ABOUT THE PORT: the probe table's words are native addresses of this file's copy of the probe data; the words of a slot (OBJ_X, OBJ_Y) are read with X doubled
; (saved on the stack for the column, X given back before the terrain read); the original's TerrainTileRead is this file's.
TerrainLookupG:
    .a8
    .i8
    asl a
    tay
    rep #$20
    .a16
    lda TerrainProbesG,y
    sta <zTemp0C
    sep #$20
    .a8
    ldy #$00
    sty <zTemp0A
    txa                         ; X the slot doubled for the words, back at the end
    asl a
    tax
TerrainLookupG_at1:
    iny                         ; the column's high offset byte: $80 marks the column absent
    lda (<zTemp0C),y
    dey
    cmp #$80
    beq TerrainLookupG_at0
    rep #$20
    .a16
    lda (<zTemp0C),y            ; the probe's X offset word
    clc
    adc OBJ_X,x
    sta <zTemp00
    iny
    iny
    lda (<zTemp0C),y            ; the probe's Y offset word
    clc
    adc OBJ_Y,x
    sta <zTemp02
    iny
    iny
    sep #$20
    .a8
    phy
    jsr TerrainTileRead
TerrainLookupG_at2:
    ldy <zTemp0A
    sta TileHit,y
    lda <zTemp00
    sta TileDepthX,y
    lda <zTemp02
    sta TileDepthY,y
    inc <zTemp0A
    ply
    lda <zTemp0A
    cmp #$04
    bne TerrainLookupG_at1
    txa                         ; the slot back; A 4, N 0, Z 1, C 1 from the compare
    lsr a
    tax
    lda <zTemp0A
    cmp #$04
    rts
TerrainLookupG_at0:
    iny
    iny
    iny
    iny
    phy
    stz <zTemp00
    stz <zTemp02
    lda #$00
    bra TerrainLookupG_at2


; @original TerrainLookupAltG 6B:960B
; WHAT IT DOES: TerrainLookupG, then a second look at each column that found floor: eight
; pixels above it, and if that too is solid the floor bits come off the column's answer.
; HOW: The same probe's offsets. The second add at $9657 goes back into the low byte of Y, 16-bit runs (rep #$20 / sep #$20): zTemp0C, OBJ_X, zTemp00, OBJ_Y, zTemp02.
; as the original has it, not the high.
; The same code as TerrainLookupAlt; this overlay's probe table is at $D771.
; Entry and exit: as TerrainLookupG.
TerrainLookupAltG:
    .a8
    .i8
    pha
    jsr TerrainLookupG
    pla
    asl a
    tay
    rep #$20
    .a16
    lda TerrainProbesG,y
    sta <zTemp0C
    sep #$20
    .a8
    ldy #$00
    sty <zTemp0A
    txa                         ; X the slot doubled for the words, back at the end
    asl a
    tax
TerrainLookupAltG_at2:
    phy
    ldy <zTemp0A
    lda TileHit,y
    ply
    and #$A1
    bmi TerrainLookupAltG_at0
    beq TerrainLookupAltG_at0
    rep #$20
    .a16
    lda (<zTemp0C),y            ; the probe's X offset word
    clc
    adc OBJ_X,x
    sta <zTemp00
    iny
    iny
    lda (<zTemp0C),y            ; the probe's Y offset word
    clc
    adc OBJ_Y,x
    sta <zTemp02
    iny
    iny
    sep #$20
    .a8
    lda #$F8
    clc
    adc <zTemp02
    sta <zTemp02
    lda #$FF
    adc <zTemp02
    sta <zTemp02
    phy
    jsr TerrainTileRead
    ldy <zTemp0A
    and #$01
    beq TerrainLookupAltG_at1
    ldy <zTemp0A
    lda TileHit,y
    and #$5E
    sta TileHit,y
TerrainLookupAltG_at1:
    ply
TerrainLookupAltG_at3:
    inc <zTemp0A
    lda <zTemp0A
    cmp #$04
    bne TerrainLookupAltG_at2
    txa                         ; the slot back; A 4, N 0, Z 1, C 1 from the compare
    lsr a
    tax
    lda <zTemp0A
    cmp #$04
    rts
TerrainLookupAltG_at0:
    iny
    iny
    iny
    iny
    bra TerrainLookupAltG_at3


; @original TerrainLookupH 6B:95AB
; WHAT IT DOES: Reads the terrain at the four columns of a probe around an object: the
; attribute, and how far into the tile, for each. A column marked as absent reads as nothing.
; HOW: The probe table gives each column's offsets from the object, and TerrainTileRead 16-bit runs (rep #$20 / sep #$20): zTemp0C, OBJ_X, zTemp00, OBJ_Y, zTemp02.
; reads there. Answers go to TileHit, TileDepthX and TileDepthY.
; The same code as TerrainLookup; this overlay's probe table is at $B23F.
; Entry: A probe, X object. Exit: A 4, N 0, Z 1, C 1, Y 16, X kept, V from the last column's
; read or add. Clobbers zTemp00-0D.
; @disc load scene 5 0 58 60
; @disc ptrs TerrainProbesH 70:B23F 14
; @disc bytes TerrainProbeDataH 70:B25B 224
; ABOUT THE PORT: the probe table's words are native addresses of this file's copy of the probe data; the words of a slot (OBJ_X, OBJ_Y) are read with X doubled
; (saved on the stack for the column, X given back before the terrain read); the original's TerrainTileRead is this file's.
TerrainLookupH:
    .a8
    .i8
    asl a
    tay
    rep #$20
    .a16
    lda TerrainProbesH,y
    sta <zTemp0C
    sep #$20
    .a8
    ldy #$00
    sty <zTemp0A
    txa                         ; X the slot doubled for the words, back at the end
    asl a
    tax
TerrainLookupH_at1:
    iny                         ; the column's high offset byte: $80 marks the column absent
    lda (<zTemp0C),y
    dey
    cmp #$80
    beq TerrainLookupH_at0
    rep #$20
    .a16
    lda (<zTemp0C),y            ; the probe's X offset word
    clc
    adc OBJ_X,x
    sta <zTemp00
    iny
    iny
    lda (<zTemp0C),y            ; the probe's Y offset word
    clc
    adc OBJ_Y,x
    sta <zTemp02
    iny
    iny
    sep #$20
    .a8
    phy
    jsr TerrainTileRead
TerrainLookupH_at2:
    ldy <zTemp0A
    sta TileHit,y
    lda <zTemp00
    sta TileDepthX,y
    lda <zTemp02
    sta TileDepthY,y
    inc <zTemp0A
    ply
    lda <zTemp0A
    cmp #$04
    bne TerrainLookupH_at1
    txa                         ; the slot back; A 4, N 0, Z 1, C 1 from the compare
    lsr a
    tax
    lda <zTemp0A
    cmp #$04
    rts
TerrainLookupH_at0:
    iny
    iny
    iny
    iny
    phy
    stz <zTemp00
    stz <zTemp02
    lda #$00
    bra TerrainLookupH_at2


; @original TerrainLookupAltH 6B:960B
; WHAT IT DOES: TerrainLookupH, then a second look at each column that found floor: eight
; pixels above it, and if that too is solid the floor bits come off the column's answer.
; HOW: The same probe's offsets. The second add at $9657 goes back into the low byte of Y, 16-bit runs (rep #$20 / sep #$20): zTemp0C, OBJ_X, zTemp00, OBJ_Y, zTemp02.
; as the original has it, not the high.
; The same code as TerrainLookupAlt; this overlay's probe table is at $B23F.
; Entry and exit: as TerrainLookupH.
TerrainLookupAltH:
    .a8
    .i8
    pha
    jsr TerrainLookupH
    pla
    asl a
    tay
    rep #$20
    .a16
    lda TerrainProbesH,y
    sta <zTemp0C
    sep #$20
    .a8
    ldy #$00
    sty <zTemp0A
    txa                         ; X the slot doubled for the words, back at the end
    asl a
    tax
TerrainLookupAltH_at2:
    phy
    ldy <zTemp0A
    lda TileHit,y
    ply
    and #$A1
    bmi TerrainLookupAltH_at0
    beq TerrainLookupAltH_at0
    rep #$20
    .a16
    lda (<zTemp0C),y            ; the probe's X offset word
    clc
    adc OBJ_X,x
    sta <zTemp00
    iny
    iny
    lda (<zTemp0C),y            ; the probe's Y offset word
    clc
    adc OBJ_Y,x
    sta <zTemp02
    iny
    iny
    sep #$20
    .a8
    lda #$F8
    clc
    adc <zTemp02
    sta <zTemp02
    lda #$FF
    adc <zTemp02
    sta <zTemp02
    phy
    jsr TerrainTileRead
    ldy <zTemp0A
    and #$01
    beq TerrainLookupAltH_at1
    ldy <zTemp0A
    lda TileHit,y
    and #$5E
    sta TileHit,y
TerrainLookupAltH_at1:
    ply
TerrainLookupAltH_at3:
    inc <zTemp0A
    lda <zTemp0A
    cmp #$04
    bne TerrainLookupAltH_at2
    txa                         ; the slot back; A 4, N 0, Z 1, C 1 from the compare
    lsr a
    tax
    lda <zTemp0A
    cmp #$04
    rts
TerrainLookupAltH_at0:
    iny
    iny
    iny
    iny
    bra TerrainLookupAltH_at3


; @original TerrainLookupI 6B:95AB
; WHAT IT DOES: Reads the terrain at the four columns of a probe around an object: the
; attribute, and how far into the tile, for each. A column marked as absent reads as nothing.
; HOW: The probe table gives each column's offsets from the object, and TerrainTileRead 16-bit runs (rep #$20 / sep #$20): zTemp0C, OBJ_X, zTemp00, OBJ_Y, zTemp02.
; reads there. Answers go to TileHit, TileDepthX and TileDepthY.
; The same code as TerrainLookup; this overlay's probe table is at $D2CF.
; Entry: A probe, X object. Exit: A 4, N 0, Z 1, C 1, Y 16, X kept, V from the last column's
; read or add. Clobbers zTemp00-0D.
; @disc load scene 5 0 64 66
; @disc ptrs TerrainProbesI 71:D2CF 10
; @disc bytes TerrainProbeDataI 71:D2E3 160
; ABOUT THE PORT: the probe table's words are native addresses of this file's copy of the probe data; the words of a slot (OBJ_X, OBJ_Y) are read with X doubled
; (saved on the stack for the column, X given back before the terrain read); the original's TerrainTileRead is this file's.
TerrainLookupI:
    .a8
    .i8
    asl a
    tay
    rep #$20
    .a16
    lda TerrainProbesI,y
    sta <zTemp0C
    sep #$20
    .a8
    ldy #$00
    sty <zTemp0A
    txa                         ; X the slot doubled for the words, back at the end
    asl a
    tax
TerrainLookupI_at1:
    iny                         ; the column's high offset byte: $80 marks the column absent
    lda (<zTemp0C),y
    dey
    cmp #$80
    beq TerrainLookupI_at0
    rep #$20
    .a16
    lda (<zTemp0C),y            ; the probe's X offset word
    clc
    adc OBJ_X,x
    sta <zTemp00
    iny
    iny
    lda (<zTemp0C),y            ; the probe's Y offset word
    clc
    adc OBJ_Y,x
    sta <zTemp02
    iny
    iny
    sep #$20
    .a8
    phy
    jsr TerrainTileRead
TerrainLookupI_at2:
    ldy <zTemp0A
    sta TileHit,y
    lda <zTemp00
    sta TileDepthX,y
    lda <zTemp02
    sta TileDepthY,y
    inc <zTemp0A
    ply
    lda <zTemp0A
    cmp #$04
    bne TerrainLookupI_at1
    txa                         ; the slot back; A 4, N 0, Z 1, C 1 from the compare
    lsr a
    tax
    lda <zTemp0A
    cmp #$04
    rts
TerrainLookupI_at0:
    iny
    iny
    iny
    iny
    phy
    stz <zTemp00
    stz <zTemp02
    lda #$00
    bra TerrainLookupI_at2


; @original TerrainLookupAltI 6B:960B
; WHAT IT DOES: TerrainLookupI, then a second look at each column that found floor: eight
; pixels above it, and if that too is solid the floor bits come off the column's answer.
; HOW: The same probe's offsets. The second add at $9657 goes back into the low byte of Y, 16-bit runs (rep #$20 / sep #$20): zTemp0C, OBJ_X, zTemp00, OBJ_Y, zTemp02, zTemp04.
; as the original has it, not the high.
; The same code as TerrainLookupAlt; this overlay's probe table is at $D2CF.
; Entry and exit: as TerrainLookupI.
TerrainLookupAltI:
    .a8
    .i8
    pha
    jsr TerrainLookupI
    pla
    asl a
    tay
    rep #$20
    .a16
    lda TerrainProbesI,y
    sta <zTemp0C
    sep #$20
    .a8
    ldy #$00
    sty <zTemp0A
    txa                         ; X the slot doubled for the words, back at the end
    asl a
    tax
TerrainLookupAltI_at2:
    phy
    ldy <zTemp0A
    lda TileHit,y
    ply
    and #$A1
    bmi TerrainLookupAltI_at0
    beq TerrainLookupAltI_at0
    rep #$20
    .a16
    lda (<zTemp0C),y            ; the probe's X offset word
    clc
    adc OBJ_X,x
    sta <zTemp00
    iny
    iny
    lda (<zTemp0C),y            ; the probe's Y offset word
    clc
    adc OBJ_Y,x
    sta <zTemp02
    iny
    iny
    sep #$20
    .a8
    lda #$F8
    clc
    adc <zTemp02
    sta <zTemp02
    lda #$FF
    adc <zTemp02
    sta <zTemp02
    phy
    jsr TerrainTileRead
    ldy <zTemp0A
    and #$01
    beq TerrainLookupAltI_at1
    ldy <zTemp0A
    lda TileHit,y
    and #$5E
    sta TileHit,y
TerrainLookupAltI_at1:
    ply
TerrainLookupAltI_at3:
    inc <zTemp0A
    lda <zTemp0A
    cmp #$04
    bne TerrainLookupAltI_at2
    txa                         ; the slot back; A 4, N 0, Z 1, C 1 from the compare
    lsr a
    tax
    lda <zTemp0A
    cmp #$04
    rts
TerrainLookupAltI_at0:
    iny
    iny
    iny
    iny
    bra TerrainLookupAltI_at3




; The original's TerrainTileRead tail (its _at1, the part that hands an attribute $80-$9B to the stage's handler): TerrainTileRead above jumps
; here. Entry: A the attribute ($80-$9B). Exit: as the handler.
; WHAT IT DOES: Goes through the table TileHandlers by the attribute less $80 and jumps to the handler, with A the attribute.
; HOW: The attribute pushed, the index made with a set carry (the original's carry is clear there and it subtracts $7F; the same result), the
; handler's native address copied to zTemp04-05 and jumped to through them; the handler returns to this routine's caller.
TerrainTileHandler:
    .a8
    .i8
    pha
    sec
    sbc #$80
    asl a
    tay
    rep #$20
    .a16
    lda TileHandlers,y
    sta <zTemp04
    sep #$20
    .a8
    pla
    jmp (zTemp04)

; @original TileStepC 6B:9752
; WHAT IT DOES: A slope tile: moves the point's row by a table on its column.
; HOW: TileStepsC by column, added to the row.
; Entry: zTemp00 column, zTemp02 row. Exit: A $81; Y, C and V as the handler's last step
; leaves them (handler_exit_shim).
; @disc load scene 5 0 19 21
; @disc code TileHandlers 6B:971A 28
; @disc bytes TileHalfStepsA 6B:97DD 8
; @disc bytes TileHalfStepsB 6B:97E5 8
; @disc bytes TileStepsC 6B:97ED 8
; @disc bytes TileRowsA 6B:97F5 64
; @disc bytes TileRowsB 6B:9835 64
; @disc bytes TileStepsD 6B:9875 8
; @disc bytes TileRowsC 6B:987D 64
; @disc bytes TileRowsD 6B:98BD 64
; @disc bytes TileRowsE 6B:9930 72
; @disc bytes TileRowOffsets 6B:9968 16
TileStepC:
    .a8
    .i8
    ldy <zTemp00
    lda TileStepsC,y
    clc
    adc <zTemp02
    sta <zTemp02
    lda #$81
    rts


; @original TileRowA 6B:975F
; WHAT IT DOES: A slope tile: gives the point a new row from a table on its row and column.
; HOW: TileRowsA, eight rows of eight.
; Entry and exit: as TileStepC.
TileRowA:
    .a8
    .i8
    lda <zTemp02
    asl a
    asl a
    asl a
    clc
    adc <zTemp00
    tay
    lda TileRowsA,y
    sta <zTemp02
    lda #$81
    rts


; @original TileRowB 6B:9770
; WHAT IT DOES: A slope tile: gives the point a new row from a table on its row and column.
; HOW: TileRowsB, eight rows of eight.
; Entry and exit: as TileStepC.
TileRowB:
    .a8
    .i8
    lda <zTemp02
    asl a
    asl a
    asl a
    clc
    adc <zTemp00
    tay
    lda TileRowsB,y
    sta <zTemp02
    lda #$81
    rts


; @original TileHalfStepA 6B:9781
; WHAT IT DOES: The tiles $87-$8A: a step that differs between the tile's left and right
; halves.
; HOW: A pair of bytes in TileHalfStepsA by tile, the second for the right half.
; Entry: A tile, zTemp00 column, zTemp02 row. Exit: as TileStepC.
TileHalfStepA:
    .a8
    .i8
    sec
    sbc #$83
    asl a
    tay
    lda <zTemp00
    and #$04
    beq TileHalfStepA_at0
    iny
TileHalfStepA_at0:
    lda TileHalfStepsA,y
    clc
    adc <zTemp02
    sta <zTemp02
    lda #$81
    rts


; @original TileHalfStepB 6B:9795
; WHAT IT DOES: The tiles $8C-$8F: as TileHalfStepA, the other way round.
; HOW: A pair of bytes in TileHalfStepsB by tile, the second for the left half.
; Entry and exit: as TileHalfStepA.
TileHalfStepB:
    .a8
    .i8
    sec
    sbc #$8C
    asl a
    tay
    lda <zTemp00
    and #$04
    bne TileHalfStepB_at0
    iny
TileHalfStepB_at0:
    lda TileHalfStepsB,y
    clc
    adc <zTemp02
    sta <zTemp02
    lda #$81
    rts


; @original TileNudgeA 6B:97A9
; WHAT IT DOES: The tiles $86 and $8B: the point's row one lower.
; HOW: An increment.
; Entry: zTemp02 row. Exit: A $81; Y, C and V kept.
TileNudgeA:
    .a8
    .i8
    inc <zTemp02
    lda #$81
    rts


; @original TileStepD 6B:97AE
; WHAT IT DOES: A slope tile: moves the point's row by a table on its column.
; HOW: TileStepsD by column, added to the row.
; Entry and exit: as TileStepC.
TileStepD:
    .a8
    .i8
    ldy <zTemp00
    lda TileStepsD,y
    clc
    adc <zTemp02
    sta <zTemp02
    lda #$81
    rts


; @original TileRowC 6B:97BB
; WHAT IT DOES: A slope tile: gives the point a new row from a table on its row and column.
; HOW: TileRowsC, eight rows of eight.
; Entry and exit: as TileStepC.
TileRowC:
    .a8
    .i8
    lda <zTemp02
    asl a
    asl a
    asl a
    clc
    adc <zTemp00
    tay
    lda TileRowsC,y
    sta <zTemp02
    lda #$81
    rts


; @original TileRowD 6B:97CC
; WHAT IT DOES: A slope tile: gives the point a new row from a table on its row and column.
; HOW: TileRowsD, eight rows of eight.
; Entry and exit: as TileStepC.
TileRowD:
    .a8
    .i8
    lda <zTemp02
    asl a
    asl a
    asl a
    clc
    adc <zTemp00
    tay
    lda TileRowsD,y
    sta <zTemp02
    lda #$81
    rts


; @original TileStepTwice 6B:98FD
; WHAT IT DOES: A slope tile: moves the row by the offset found through the column's offset.
; HOW: One past the column's byte of TileRowOffsets indexes that table again.
; Entry and exit: as TileStepC.
TileStepTwice:
    .a8
    .i8
    ldy <zTemp00
    lda TileRowOffsets,y
    inc a
    tay
    bra TileStepOffset_at0


; @original TileRowOffset 6B:9906
; WHAT IT DOES: A slope tile: a new row from TileRowsE, with the column's offset for its column.
; HOW: Row times eight, plus the offset and one, indexes the table.
; Entry and exit: as TileStepC.
TileRowOffset:
    .a8
    .i8
    lda <zTemp02
    asl a
    asl a
    asl a
    ldy <zTemp00
    clc
    adc TileRowOffsets,y
    inc a
    bra TileRowE_at0


; @original TileStepOffset 6B:9914
; WHAT IT DOES: A slope tile: moves the row by one more than the column's offset.
; HOW: TileRowOffsets by column, added to the row with one.
; Entry and exit: as TileStepC.
TileStepOffset:
    .a8
    .i8
    ldy <zTemp00
TileStepOffset_at0:
    lda <zTemp02
    clc
    adc TileRowOffsets,y
    inc a
    bra TileRowE_at1


; @original TileRowE 6B:991F
; WHAT IT DOES: A slope tile: gives the point a new row from a table on its row and column.
; HOW: TileRowsE, eight rows of eight.
; Entry and exit: as TileStepC.
TileRowE:
    .a8
    .i8
    lda <zTemp02
    asl a
    asl a
    asl a
    clc
    adc <zTemp00
TileRowE_at0:
    tay
    lda TileRowsE,y
TileRowE_at1:
    sta <zTemp02
    lda #$81
    rts


; @original TileNudgeB 6B:9970
; WHAT IT DOES: The tile $94: the point's row one lower.
; HOW: An increment.
; Entry and exit: as TileNudgeA.
TileNudgeB:
    .a8
    .i8
    inc <zTemp02
    lda #$81
    rts


; @original TileLift7 6B:9975
; WHAT IT DOES: The tile $95: the point's row seven higher.
; HOW: A subtract.
; Entry: zTemp02 row. Exit: A $81; C and V from the subtract; Y kept.
TileLift7:
    .a8
    .i8
    lda <zTemp02
    sec
    sbc #$07
    sta <zTemp02
    lda #$81
    rts


; @original TileLift6 6B:997F
; WHAT IT DOES: The tile $96: the point's row six higher.
; HOW: A subtract.
; Entry: zTemp02 row. Exit: A $81; C and V from the subtract; Y kept.
TileLift6:
    .a8
    .i8
    lda <zTemp02
    sec
    sbc #$06
    sta <zTemp02
    lda #$81
    rts


; @original TileLift5 6B:9989
; WHAT IT DOES: The tile $97: the point's row five higher.
; HOW: A subtract.
; Entry: zTemp02 row. Exit: A $81; C and V from the subtract; Y kept.
TileLift5:
    .a8
    .i8
    lda <zTemp02
    sec
    sbc #$05
    sta <zTemp02
    lda #$81
    rts


; @original TileLift4 6B:9993
; WHAT IT DOES: The tile $98: the point's row four higher.
; HOW: A subtract.
; Entry: zTemp02 row. Exit: A $81; C and V from the subtract; Y kept.
TileLift4:
    .a8
    .i8
    lda <zTemp02
    sec
    sbc #$04
    sta <zTemp02
    lda #$81
    rts


; @original TileLift3 6B:999D
; WHAT IT DOES: The tile $99: the point's row three higher.
; HOW: A subtract.
; Entry: zTemp02 row. Exit: A $81; C and V from the subtract; Y kept.
TileLift3:
    .a8
    .i8
    lda <zTemp02
    sec
    sbc #$03
    sta <zTemp02
    lda #$81
    rts


; @original TileLift2 6B:99A7
; WHAT IT DOES: The tile $9A: the point's row two higher.
; HOW: A subtract.
; Entry: zTemp02 row. Exit: A $81; C and V from the subtract; Y kept.
TileLift2:
    .a8
    .i8
    lda <zTemp02
    sec
    sbc #$02
    sta <zTemp02
    lda #$81
    rts


; @original TileLift1 6B:99B1
; WHAT IT DOES: The tile $9B: the point's row one higher.
; HOW: A subtract.
; Entry: zTemp02 row. Exit: A $81; C and V from the subtract; Y kept.
TileLift1:
    .a8
    .i8
    lda <zTemp02
    sec
    sbc #$01
    sta <zTemp02
    lda #$81
    rts

