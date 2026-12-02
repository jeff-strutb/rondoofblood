; The terrain read, written fresh for the SNES from asm/rondo/object/terrain.s's TerrainTileRead (the copy Stage 0
; runs, in its overlay at 6B:967F), with the stage overlay's vector to it. The original asks the PC Engine's VDC
; for the background table's word at the point; the port keeps its own copy of that table in BW-RAM
; (TerrainMap) and of the stage's list buffer ($7D00-$7FFF, TerrainList), both made at build time from the
; disc by tools/snes/logic/terraindata.py for Stage 0's section and laid in RAM by whatever starts the stage
; (the proof's harness, the play cartridge's start). The rest is the original's logic, converted.
; Conventions: snes/game/player_input.s's head.
;
; Two pieces of memory of the port's own, past BW-RAM's first 8 KB (long addresses; not in state.map, which
; places the original's base RAM):
;   TerrainMap    $41:0000  4,096 words: the 64 by 64 background table, word = palette << 12 | tile
;   TerrainList   $41:2000  768 bytes: the original's $7D00-$7FFF

.p816
.include "state.inc"

.export StageVec8006_050D, TerrainTileRead, TerrainMap, TerrainList
.import TerrainTileHandler

TerrainMap  = $410000
TerrainList = $412000

.segment "CODE"
.a8
.i8

; @original StageVec8006_050D 6B:8006
; WHAT IT DOES: The stage overlay's vector to the terrain read. HOW: A jump. Entry, exit: as TerrainTileRead.
StageVec8006_050D:
    jmp TerrainTileRead

; @original TerrainTileRead 6B:967F
; WHAT IT DOES: Says what the map holds at a point: the attribute of the background tile there, 0 if its page
; has none; attributes $80-$9B go to the stage's handlers (slopes and steps; none in Stage 0's recordings).
; HOW: The point plus the scroll (ScrollX, ScrollY: words) gives the tile's place in the 64 by 64 table and the
; pixel within it (zTemp00 across, zTemp02 down); the table's word from TerrainMap (where the original reads
; VRAM through the VDC); its high bits pick a page of TerrainList (the original's $7D00 + page bytes) and its
; low byte the attribute there, through zTemp08-09 as the original leaves them. The flags the original's
; adds leave (C and V) are kept across the port's own index arithmetic with PHP and PLP.
; Entry: zTemp00-01 X, zTemp02-03 Y. Exit: A the answer, zTemp00 the column, zTemp02 the row; Y the page
; index; X kept. Clobbers zTemp04-09.
; @proof replaces VecSelectVramReadAddress VecSelectVramData: the original's VDC read (their one base RAM write is
; zVdcReg, not state on the SNES); every recorded call proved by tools/snes/logic/terraincheck.py.
TerrainTileRead:
    lda <zTemp00
    clc
    adc ScrollX
    sta <zTemp04
    lda <zTemp01
    adc ScrollX+1
    and #$01
    lsr a
    lda <zTemp04
    ror a
    lsr a
    lsr a
    and #$3F
    sta <zTemp05
    lda <zTemp04
    and #$07
    sta <zTemp00
    lda <zTemp02
    clc
    adc ScrollY
    sta <zTemp06
    lda <zTemp03
    adc ScrollY+1
    and #$01
    sta <zTemp07
    lda <zTemp06
    asl a
    rol <zTemp07
    asl a
    rol <zTemp07
    asl a
    rol <zTemp07
    and #$C0
    clc
    adc <zTemp05
    sta <zTemp05
    lda <zTemp06
    and #$07
    sta <zTemp02
    lda <zTemp05
    sta <zTemp06
    phx                         ; the table's word at zTemp07:zTemp05, from the port's copy
    php
    lda <zTemp07
    xba
    lda <zTemp05
    rep #$30
.a16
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
    plp
    plx
    phx                         ; the page by the word's high bits (the original's SaveBuffer,y)
    tyx
    lda f:TerrainList,x
    plx
    ora #$00                    ; N and Z from the page again (PLX took them)
    bmi @none
    lda <zTemp08
    clc
    adc #$00
    sta <zTemp08
    phx
    tyx
    lda f:TerrainList,x
    plx
    adc #$7D
    sta <zTemp09
    phx                         ; the original's LDA (zTemp08): TerrainList + (zTemp09 - $7D) * 256 + zTemp08
    php
    lda <zTemp09
    sec
    sbc #$7D
    xba
    lda <zTemp08
    rep #$10
.i16
    tax
    lda f:TerrainList,x
    sep #$10
.i8
    plp
    plx
    ora #$00                    ; N and Z from the attribute; C and V the add's, as the original
    bmi @handler
    rts
@none:
    lda #$00
@done:
    rts
@handler:
    cmp #$9C
    bcs @done
    jmp TerrainTileHandler      ; the stage's handlers for $80-$9B (pending.d/terrain.inc)
