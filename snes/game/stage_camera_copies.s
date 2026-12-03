; The camera's stage-program copies: asm/rondo/system/stage_camera_copies.s converted for the SA-1. The camera module of two stage
; programs (the one at disc sector 10C5, a secret stage's, and the one at 12D5, stage 12's): the same routines, each with its own
; tables and callee names. Conventions: snes/game/CONVENTIONS.md, snes/game/player_input.s's head, huc.inc, slot.inc.
;
; The scroll quantities are words here: the original's ScrollXLo/ScrollXHi (and the Y, step and Bg arrays) are one word per layer
; (snes/game/WORDS.txt), so `ScrollXLo+k` is ScrollX+2k and `ScrollXHi+k` is ScrollX+2k+1. A word is read and written 16-bit; an access
; indexed by the layer (X) goes through that layer's slot doubled in Y or X (the register the routine does not need is pushed and pulled back).
;
; The routines that dereference the block-table pointers (zTemp04, zTemp0C) read through the data bank their caller has; the pointers
; are set by SelectBlockTablesL/N of another file (see hw/stage_camera_copies.txt).

.p816
.include "state.inc"
.include "xram.inc"
.include "huc.inc"
.include "slot.inc"


.export ScrollSpeedsFromBands10C5, CameraStep10C5, StageCameraModeDispatch10C5, ScrollYFromLevelWord10C5
.export ScrollStepXHalfOf0To110C5, ScrollStepXHalfOf010C5, ScrollStepXHalf10C5, CameraMode1B10C5
.export CameraMode1910C5, CameraMode1710C5, CameraMode1610C5, CameraMode1510C5
.export CameraWaterWave10C5, CameraMode1410C5, CameraMode1310C5, CameraMode1210C5
.export CameraMode1110C5, CameraMode1010C5, CameraMode0F10C5, CameraMode0D10C5
.export CameraMode0310C5, CameraMode1C10C5, CameraMode0410C5, CameraMode0610C5
.export CameraMode0710C5, ScrollYHeldByX10C5, ScrollYAtTop10C5, ScrollYSlideDown10C5
.export ScrollYAtBottom10C5, ScrollYSlideBy8410C5, ScrollYSlideBy410C5, CameraMode1A10C5
.export CameraMode00KeepY10C5, CameraMode0810C5, CameraMode1D10C5, CameraMode0E10C5
.export CameraMode0910C5, CameraMode0C10C5, CameraMode0B10C5, CameraMode0A10C5
.export CameraBandsBlocks10C5, CameraBandsY10C5, CameraParallaxSteps10C5, CameraParallaxAdvance10C5
.export CameraMode00Set10C5, CameraMode0010C5, CameraMode0110C5, CameraMode0210C5
.export ColumnDueLeft10C5, ColumnDue10C5, DrawBlockColumn10C5, BlockIndexForPlace10C5
.export BitmapBitShifted10C5, RowDueUp10C5, RowDueAt10C5, DrawBlockRow10C5
.export StageSetUpScroll10C5, ScrollXAddWrap10C5, StageSetUpScrollByEffect10C5, ScrollSpeedsFromBands12D5
.export CameraStep12D5, StageCameraModeDispatch12D5, ScrollYFromLevelWord12D5, ScrollStepXHalfOf0To112D5
.export ScrollStepXHalfOf012D5, ScrollStepXHalf12D5, CameraMode1B12D5, CameraMode1912D5
.export CameraMode1712D5, CameraMode1612D5, CameraMode1512D5, CameraWaterWave12D5
.export CameraMode1412D5, CameraMode1312D5, CameraMode1212D5, CameraMode1112D5
.export CameraMode1012D5, CameraMode0F12D5, CameraMode0D12D5, CameraMode0312D5
.export CameraMode1C12D5, CameraMode0412D5, CameraMode0612D5, CameraMode0712D5
.export ScrollYHeldByX12D5, ScrollYAtTop12D5, ScrollYSlideDown12D5, ScrollYAtBottom12D5
.export ScrollYSlideBy8412D5, ScrollYSlideBy412D5, CameraMode1A12D5, CameraMode00KeepY12D5
.export CameraMode0812D5, CameraMode1D12D5, CameraMode0E12D5, CameraMode0912D5
.export CameraMode0C12D5, CameraMode0B12D5, CameraMode0A12D5, CameraBandsBlocks12D5
.export CameraBandsY12D5, CameraParallaxSteps12D5, CameraParallaxAdvance12D5, CameraMode00Set12D5
.export CameraMode0012D5, CameraMode0112D5, CameraMode0212D5, ScreenMapAtEntry12D5
.export ScreenMapAt12D5, AdvanceScrollY12D5, ColumnDueLeft12D5, ColumnDue12D5
.export DrawBlockColumn12D5, BlockIndexForPlace12D5, BitmapBitShifted12D5, ScrollYPlusOffset12D5
.export RowDueUp12D5, RowDueAt12D5, DrawBlockRow12D5, StageSetUpScroll12D5
.export ScrollXAddWrap12D5, StageSetUpScrollByEffect12D5

.segment "CODE"
.a8
.i8
; XY_BACK: the X and Y pushed (X first) put back; A and every flag kept.
.macro XY_BACK
    php
    pha
    lda 3,s
    tay
    lda 4,s
    tax
    lda 2,s
    sta 3,s
    sta 4,s
    pla
    plp
    plp
    plp
.endmacro



; ---- the camera module of the stage program at sector 10C5 ----
; @disc load scene 5 0 67 69
; @disc code CameraModes10C5 6F:A476 30 pick=A4D5:CameraMode1B10C5,A4F7:CameraMode1910C5,A58B:CameraMode1710C5,A5A0:CameraMode1610C5,A5B4:CameraMode1510C5,A5FF:CameraMode1410C5,A615:CameraMode1310C5,A685:CameraMode1210C5,A71D:CameraMode1110C5,A724:CameraMode1010C5,A755:CameraMode0F10C5,A77B:CameraMode0D10C5,A786:CameraMode0310C5,A7DB:CameraMode1C10C5,A7F7:CameraMode0410C5,A807:CameraMode0610C5,A822:CameraMode0710C5,A8B9:CameraMode1A10C5,A8F6:CameraMode0810C5,A934:CameraMode1D10C5,A959:CameraMode0E10C5,A980:CameraMode0910C5,A9B3:CameraMode0C10C5,A9BB:CameraMode0B10C5,A9BF:CameraMode0A10C5,AA34:CameraMode0010C5,AA3F:CameraMode0110C5,AA4A:CameraMode0210C5
; @disc bytes LayerPlaceOffsetsLo10C5 6F:AB10 2
; @disc bytes LayerPlaceOffsetsHi10C5 6F:AB12 2
; @disc bytes EffectColumnBlocks10C5 6F:AD24 29

; @original ScrollSpeedsFromBands10C5 6F:A403
; WHAT IT DOES: ScrollSpeedsFromBands's copy in the program at 10C5, its camera module $390 on.
; HOW: ScrollSpeedsFromBands's body.
; Each layer's speed is the low byte of ScrollX (ScrollY) less that of ScrollBgx (ScrollBgy): the speed arrays hold one byte, so these are 8-bit reads of the words' low bytes; the slot doubled in Y once a layer, Y pushed and pulled back (YKEEP: A and the flags kept).
; Entry, exit: as ScrollSpeedsFromBands.
ScrollSpeedsFromBands10C5:
.a8
.i8
    phy
    ldx #$07
ScrollSpeedsFromBands10C5_at0:
    txa
    asl a
    tay
    lda ScrollX,y
    sec
    sbc ScrollBgx,y
    sta ScrollSpeedX,x
    lda ScrollY,y
    sec
    sbc ScrollBgy,y
    sta ScrollSpeedY,x
    dex
    bpl ScrollSpeedsFromBands10C5_at0
    YKEEP
    rts

; @original CameraStep10C5 6F:A41D
; WHAT IT DOES: CameraStep's copy in the program at 10C5, its camera module $390 on.
; HOW: CameraStep's body with the module's addresses and returns moved.
; The player's OBJ_Y gets the negated Y speed (a signed byte, sign-extended to 16 bits) by one 16-bit add (C, V, N as the original; Z differs; XBA makes A the sum's high byte again, with N and Z from it). zTemp00, the original's scratch sign byte, is no longer written.
; Entry, exit: as CameraStep.
CameraStep10C5:
.a8
.i8
    CALL ClearScrollSpeedsB
    jsr StageCameraModeDispatch10C5
    jsr ScrollSpeedsFromBands10C5
    lda CameraMode
    cmp #$04
    beq CameraStep10C5_at0
    cmp #$05
    beq CameraStep10C5_at0
    cmp #$07
    beq CameraStep10C5_at0
    cmp #$09
    beq CameraStep10C5_at0
    cmp #$0D
    beq CameraStep10C5_at0
    cmp #$13
    beq CameraStep10C5_at0
    cmp #$15
    beq CameraStep10C5_at0
    cmp #$16
    beq CameraStep10C5_at0
    cmp #$1C
    beq CameraStep10C5_at0
    rts
CameraStep10C5_at0:
    lda ScrollSpeedY
    eor #$FF
    inc a
    tay
    rep #$20
.a16
    and #$00FF
    eor #$0080
    sec
    sbc #$0080
    clc
    adc OBJ_Y
    sta OBJ_Y
    sep #$20
.a8
    xba
    rts

; @original StageCameraModeDispatch10C5 6F:A46B
; WHAT IT DOES: StageCameraModeDispatch's copy in the program at 10C5, its camera module $390 on.
; HOW: StageCameraModeDispatch's body with the module's addresses and returns moved.
; Entry, exit: as StageCameraModeDispatch.
StageCameraModeDispatch10C5:
.a8
.i8
    lda CameraMode
    asl a
    bcc StageCameraModeDispatch10C5_at0
    rts
StageCameraModeDispatch10C5_at0:
    tax
    jmp (CameraModes10C5,x)

; @original ScrollYFromLevelWord10C5 6F:A4B2
; WHAT IT DOES: ScrollYFromLevelWord's copy in the program at 10C5, its camera module $390 on.
; HOW: ScrollYFromLevelWord's body.
; ScrollY (layer 0) is one 16-bit copy of the level word RasterWaterWanted-LevelYHi (A, N, Z differ; the dispatcher reads none).
; Entry, exit: as ScrollYFromLevelWord.
ScrollYFromLevelWord10C5:
.a8
.i8
    rep #$20
.a16
    lda RasterWaterWanted
    sta ScrollY
    sep #$20
.a8
    rts

; @original ScrollStepXHalfOf0To110C5 6F:A4BF
; WHAT IT DOES: ScrollStepXHalfOf0To1's copy in the program at 10C5, its camera module $390 on.
; HOW: ScrollStepXHalfOf0To1's body.
; Entry, exit: as ScrollStepXHalfOf0To1.
ScrollStepXHalfOf0To110C5:
.a8
.i8
    ldy #$01

; @original ScrollStepXHalfOf010C5 6F:A4C1
; WHAT IT DOES: ScrollStepXHalfOf0's copy in the program at 10C5, its camera module $390 on.
; HOW: ScrollStepXHalfOf0's body.
; Entry, exit: as ScrollStepXHalfOf0.
ScrollStepXHalfOf010C5:
.a8
.i8
    CLX_KEEP

; @original ScrollStepXHalf10C5 6F:A4C2
; WHAT IT DOES: ScrollStepXHalf's copy in the program at 10C5, its camera module $390 on.
; HOW: ScrollStepXHalf's body.
; The step is halved as a word (arithmetic right: CMP #$8000 puts the sign in C, then a 16-bit ROR of A): C is the bit shifted out as the original; A's low byte is the original's; N, Z differ and nothing reads them.
; Entry, exit: as ScrollStepXHalf.
; HOW (port): both slots doubled to reach the words (X and Y pushed and put back by XY_BACK); the shift is the original's: the high byte's sign into C, then ROR high, ROR low.
ScrollStepXHalf10C5:
.a8
.i8
    phx
    phy
    txa
    asl a
    tax
    tya
    asl a
    tay
    rep #$20
.a16
    lda ScrollStepX,x
    cmp #$8000
    ror a
    sta ScrollStepX,y
    sep #$20
.a8
    XY_BACK
    rts

; @original CameraMode1B10C5 6F:A4D5
; WHAT IT DOES: CameraMode1B's copy in the program at 10C5, its camera module $390 on.
; HOW: CameraMode1B's body with the module's addresses and returns moved.
; ScrollStepX of layer 1 = $FFC0 is one 16-bit store (A, N, Z differ; the next load sets A).
; Entry, exit: as CameraMode1B.
CameraMode1B10C5:
.a8
.i8
    lda #$08
    CLY_KEEP
    jsr CameraMode00Set10C5
    stz ScrollY
    lda #$08
    sta ScrollColumnBlocks
    lda #$BF
    sta ScrollY+2
    rep #$20
.a16
    lda #$FFC0
    sta ScrollStepX+2
    sep #$20
.a8
    ldx #$01
    JUMP AdvanceScrollXB

; @original CameraMode1910C5 6F:A4F7
; WHAT IT DOES: CameraMode19's copy in the program at 10C5, its camera module $390 on.
; HOW: CameraMode19's body with the module's addresses and returns moved.
; The three parallax steps are ScrollStepX less $0040, $0020 and $0010 as 16-bit subtracts (C, V, N as the original; Z, A differ; the next call or load sets them).
; Entry, exit: as CameraMode19.
CameraMode1910C5:
.a8
.i8
    lda #$03
    sta ScrollColumnBlocks
    lda #$40
    sta ScrollY
    jsr CameraMode0010C5
    stz ScrollY
    lda #$08
    sta ScrollColumnBlocks
    jsr ScrollStepXHalfOf0To110C5
    rep #$20
.a16
    sec
    lda ScrollStepX+2
    sbc #$0040
    sta ScrollStepX+8
    sep #$20
.a8
    ldx #$01
    ldy #$02
    jsr ScrollStepXHalf10C5
    rep #$20
.a16
    sec
    lda ScrollStepX+4
    sbc #$0020
    sta ScrollStepX+10
    sep #$20
.a8
    ldx #$02
    ldy #$03
    jsr ScrollStepXHalf10C5
    rep #$20
.a16
    sec
    lda ScrollStepX+6
    sbc #$0010
    sta ScrollStepX+12
    sep #$20
.a8
    lda #$06
    sta ScrollColumnBlocks+1
    lda #$C0
    sta ScrollY+2
    ldx #$01
    CALL AdvanceScrollXB
    jsr ColumnDue10C5
    stz ScrollY+2
    lda #$06
    sta ScrollColumnBlocks+2
    lda #$A0
    sta ScrollY+4
    ldx #$02
    CALL AdvanceScrollXB
    jsr ColumnDue10C5
    stz ScrollY+4
    ldx #$03
    CALL AdvanceScrollXB
    inx
    CALL AdvanceScrollXB
    inx
    CALL AdvanceScrollXB
    inx
    JUMP AdvanceScrollXB

; @original CameraMode1710C5 6F:A58B
; WHAT IT DOES: CameraMode17's copy in the program at 10C5, its camera module $390 on.
; HOW: CameraMode17's body with the module's addresses and returns moved.
; Entry, exit: as CameraMode17.
CameraMode1710C5:
.a8
.i8
    CLX_KEEP
    CALL AdvanceScrollXB
    jsr ColumnDue10C5
    CLX_KEEP
    CALL AdvanceScrollYB
    jsr RowDueAt10C5
    lda ScrollY
    sta ScrollYOffset
    rts

; @original CameraMode1610C5 6F:A5A0
; WHAT IT DOES: CameraMode16's copy in the program at 10C5, its camera module $390 on.
; HOW: CameraMode16's body with the module's addresses and returns moved.
; Entry, exit: as CameraMode16.
CameraMode1610C5:
.a8
.i8
    lda ScrollX+1
    sta ScrollX+5
    TST_KEEP $03, <zWaveCounter
    bne CameraMode1510C5
    lda ScrollX+4
    inc a
    and #$3F
    sta ScrollX+4

; @original CameraMode1510C5 6F:A5B4
; WHAT IT DOES: CameraMode15's copy in the program at 10C5, its camera module $390 on.
; HOW: CameraMode15's body with the module's addresses and returns moved.
; ScrollY (layer 0) is cleared by one 16-bit STZ.
; Entry, exit: as CameraMode15.
CameraMode1510C5:
.a8
.i8
    jsr CameraWaterWave10C5
    rep #$20
.a16
    stz ScrollY
    sep #$20
.a8
    jsr CameraMode0010C5
    jsr ScrollYFromLevelWord10C5
    lda ScrollYHiScreen
    inc a
    and #$FE
    sta ScrollYHiScreen
    rts

; @original CameraWaterWave10C5 6F:A5CD
; WHAT IT DOES: CameraWaterWave's copy in the program at 10C5, its camera module $390 on.
; HOW: CameraWaterWave's body with the module's addresses and returns moved.
; The sine scale $0C00 (zTemp00-01) is one 16-bit store; the level word RasterWaterWanted-LevelYHi is the product's high byte (a signed byte, sign-extended to 16 bits) plus $000C by one 16-bit add (zTemp00, the original's scratch sign byte, is no longer written; C, V, N as the original's high-byte add; the byte store of the CameraWavePhase after it sets A).
; Entry, exit: as CameraWaterWave.
CameraWaterWave10C5:
.a8
.i8
    rep #$20
.a16
    lda #$0C00
    sta <zTemp00
    sep #$20
.a8
    lda CameraWavePhase
    clc
    adc #$C0
    CALL VecScaleBySine
    lda <zPlaneRowsLeft
    rep #$20
.a16
    and #$00FF
    eor #$0080
    sec
    sbc #$0080
    clc
    adc #$000C
    sta RasterWaterWanted
    sep #$20
.a8
    lda #$01
    clc
    adc CameraWavePhase
    sta CameraWavePhase
    rts

; @original CameraMode1410C5 6F:A5FF
; WHAT IT DOES: CameraMode14's copy in the program at 10C5, its camera module $390 on.
; HOW: CameraMode14's body with the module's addresses and returns moved.
; Entry, exit: as CameraMode14.
CameraMode1410C5:
.a8
.i8
    lda #$08
    CLY_KEEP
    jsr CameraMode00Set10C5
    stz ScrollY
    lda #$08
    sta ScrollColumnBlocks
    lda #$01
    sta ScrollY+9
    jmp CameraParallaxSteps10C5

; @original CameraMode1310C5 6F:A615
; WHAT IT DOES: CameraMode13's copy in the program at 10C5, its camera module $390 on.
; HOW: CameraMode13's body with the module's addresses and returns moved.
; The three step sums are 16-bit adds of ScrollStepX words ($0010 added to the second before it is stored; the original stored it and added again, which gives the same word); C, V, N as the original's last add; Z, A differ and the next load sets them.
; Entry, exit: as CameraMode13.
CameraMode1310C5:
.a8
.i8
    ldy #$03
    jsr ScrollStepXHalfOf010C5
    ldx #$03
    ldy #$04
    jsr ScrollStepXHalf10C5
    ldx #$04
    ldy #$05
    jsr ScrollStepXHalf10C5
    rep #$20
.a16
    clc
    lda ScrollStepX+8
    adc ScrollStepX+10
    sta ScrollStepX+4
    clc
    lda ScrollStepX+6
    adc ScrollStepX+10
    clc
    adc #$0010
    sta ScrollStepX+2
    sep #$20
.a8
    lda #$03
    ldy #$A0
    jsr CameraMode00Set10C5
    ldx #$02
    lda #$05
    sta ScrollColumnBlocks+2
    CALL AdvanceScrollXB
    jsr ColumnDue10C5
    jsr ScrollYFromLevelWord10C5
    lda #$01
    sta ScrollY+1
    lda ScrollY
    sta ScrollY+4
    ldx #$01
    JUMP AdvanceScrollXB

; @original CameraMode1210C5 6F:A685
; WHAT IT DOES: CameraMode12's copy in the program at 10C5, its camera module $390 on.
; HOW: CameraMode12's body with the module's addresses and returns moved.
; ScrollStepX words are added and stored by 16-bit adds (two layers' step plus the offset word twice; the offset word is then cleared by one 16-bit STZ) and ScrollY of layer 1 = $013F is one 16-bit store; C, V, N as the original's last add; Z, A differ and the next load sets them.
; Entry, exit: as CameraMode12.
CameraMode1210C5:
.a8
.i8
    rep #$20
.a16
    clc
    lda ScrollStepX
    adc ScrollStepX+12
    sta ScrollStepX+6
    clc
    adc ScrollStepX+12
    sta ScrollStepX+8
    stz ScrollStepX+12
    sep #$20
.a8
    jsr ScrollStepXHalfOf0To110C5
    rep #$20
.a16
    lda #$013F
    sta ScrollY+2
    sep #$20
.a8
    ldx #$01
    ldy #$05
    jsr ScrollStepXHalf10C5
    ldx #$05
    ldy #$02
    jsr ScrollStepXHalf10C5
    rep #$20
.a16
    clc
    lda ScrollStepX+10
    adc ScrollStepX+4
    sta ScrollStepX+4
    sep #$20
.a8
    lda #$02
    ldy #$C0
    jsr CameraMode00Set10C5
    ldx #$03
    lda #$04
    sta ScrollColumnBlocks+3
    lda #$40
    sta ScrollY+6
    CALL AdvanceScrollXB
    jsr ColumnDue10C5
    lda #$47
    sta ScrollY+6
    ldx #$01
    CALL AdvanceScrollXB
    ldx #$04
    CALL AdvanceScrollXB
    ldx #$02
    lda #$02
    sta ScrollColumnBlocks+2
    stz ScrollY
    CALL AdvanceScrollXB
    jmp ColumnDue10C5

; @original CameraMode1110C5 6F:A71D
; WHAT IT DOES: CameraMode11's copy in the program at 10C5, its camera module $390 on.
; HOW: CameraMode11's body with the module's addresses and returns moved.
; Entry, exit: as CameraMode11.
CameraMode1110C5:
.a8
.i8
    CLX_KEEP
    CALL AdvanceScrollXB
    jmp CameraParallaxSteps10C5

; @original CameraMode1010C5 6F:A724
; WHAT IT DOES: CameraMode10's copy in the program at 10C5, its camera module $390 on.
; HOW: CameraMode10's body with the module's addresses and returns moved.
; Entry, exit: as CameraMode10.
CameraMode1010C5:
.a8
.i8
    lda #$08
    CLY_KEEP
    jsr CameraMode00Set10C5
    stz ScrollY
    lda #$08
    sta ScrollColumnBlocks
    jsr ScrollStepXHalfOf0To110C5
    lda #$80
    sta ScrollStepX+8
    ldx #$01
    ldy #$02
    jsr ScrollStepXHalf10C5
    lda #$40
    sta ScrollStepX+10
    ldx #$02
    ldy #$03
    jsr ScrollStepXHalf10C5
    lda #$20
    sta ScrollStepX+12
    jmp CameraParallaxAdvance10C5

; @original CameraMode0F10C5 6F:A755
; WHAT IT DOES: CameraMode0F's copy in the program at 10C5, its camera module $390 on.
; HOW: CameraMode0F's body with the module's addresses and returns moved.
; Entry, exit: as CameraMode0F.
CameraMode0F10C5:
.a8
.i8
    CLX_KEEP
    CALL AdvanceScrollXB
    jsr ScrollYFromLevelWord10C5
    stz ScrollYOffset
    lda #$40
    sta ScrollStepX+4
    lda #$01
    sta ScrollStepX+7
    lda #$04
    sta ScrollStepX+9
    lda #$08
    sta ScrollStepX+11
    lda #$0A
    sta ScrollStepX+13
    jmp CameraParallaxAdvance10C5

; @original CameraMode0D10C5 6F:A77B
; WHAT IT DOES: CameraMode0D's copy in the program at 10C5, its camera module $390 on.
; HOW: CameraMode0D's body with the module's addresses and returns moved.
; Entry, exit: as CameraMode0D.
CameraMode0D10C5:
.a8
.i8
    CLX_KEEP
    CALL AdvanceScrollXB
    jsr ScrollYFromLevelWord10C5
    stz ScrollYOffset
    rts

; @original CameraMode0310C5 6F:A786
; WHAT IT DOES: CameraMode03's copy in the program at 10C5, its camera module $390 on.
; HOW: CameraMode03's body with the module's addresses and returns moved.
; ScrollStepX of layer 2 is the sum of two step words by one 16-bit add; ScrollX of layer 1 is layer 0's ScrollX shifted right once as a word (16-bit LSR; the original's LSR/ROR chain); ScrollY of layer 1 = $0100 is one 16-bit store. C of the shift as the original; N differs (always 0) and Z differs; nothing reads them.
; Entry, exit: as CameraMode03.
CameraMode0310C5:
.a8
.i8
    lda #$01
    ldy #$C0
    jsr CameraMode00Set10C5
    stz ScrollY
    lda #$08
    sta ScrollColumnBlocks
    ldy #$03
    jsr ScrollStepXHalfOf010C5
    ldx #$03
    ldy #$04
    jsr ScrollStepXHalf10C5
    rep #$20
.a16
    clc
    lda ScrollStepX+6
    adc ScrollStepX+8
    sta ScrollStepX+4
    sep #$20
.a8
    lda #$06
    sta ScrollColumnBlocks+2
    ldx #$02
    CALL AdvanceScrollXB
    jsr ColumnDue10C5
    rep #$20
.a16
    lda ScrollX
    lsr a
    sta ScrollX+2
    sep #$20
.a8
    rep #$20
.a16
    lda #$0100
    sta ScrollY+2
    sep #$20
.a8
    stz ScrollYOffset
    rts

; @original CameraMode1C10C5 6F:A7DB
; WHAT IT DOES: CameraMode1C's copy in the program at 10C5, its camera module $390 on.
; HOW: CameraMode1C's body with the module's addresses and returns moved.
; Entry, exit: as CameraMode1C.
CameraMode1C10C5:
.a8
.i8
    stz ScrollY
    lda #$01
    sta ScrollY+1
    jsr CameraMode0010C5
    lda RasterWaterWanted
    ora LevelYHi
    beq CameraMode1C10C5_at0
    jsr ScrollYFromLevelWord10C5
CameraMode1C10C5_at0:
    lda #$01
    sta ScrollYOffset
    rts

; @original CameraMode0410C5 6F:A7F7
; WHAT IT DOES: CameraMode04's copy in the program at 10C5, its camera module $390 on.
; HOW: CameraMode04's body with the module's addresses and returns moved.
; ScrollY (layer 0) is cleared by one 16-bit STZ.
; Entry, exit: as CameraMode04.
CameraMode0410C5:
.a8
.i8
    rep #$20
.a16
    stz ScrollY
    sep #$20
.a8
    jsr CameraMode0010C5
    jsr ScrollYFromLevelWord10C5
    stz ScrollYOffset
    rts

; @original CameraMode0610C5 6F:A807
; WHAT IT DOES: CameraMode06's copy in the program at 10C5, its camera module $390 on.
; HOW: CameraMode06's body with the module's addresses and returns moved.
; ScrollX of layer 1 is layer 0's ScrollX shifted right once as a word (16-bit LSR; the original's LSR/ROR chain); N, Z differ and nothing reads them.
; Entry, exit: as CameraMode06.
CameraMode0610C5:
.a8
.i8
    lda ScrollX+2
    sta ScrollBgx+2
    jsr CameraMode0010C5
    rep #$20
.a16
    lda ScrollX
    lsr a
    sta ScrollX+2
    sep #$20
.a8
    stz ScrollYOffset
    rts

; @original CameraMode0710C5 6F:A822
; WHAT IT DOES: CameraMode07's copy in the program at 10C5, its camera module $390 on.
; HOW: CameraMode07's body with the module's addresses and returns moved.
; ScrollY (layer 0) is saved and restored as one 16-bit word.
; Entry, exit: as CameraMode07.
CameraMode0710C5:
.a8
.i8
    rep #$20
.a16
    lda ScrollY
    pha
    sep #$20
.a8
    lda ScrollYHiScreen
    pha
    jsr CameraMode0010C5
    pla
    sta ScrollYHiScreen
    rep #$20
.a16
    pla
    sta ScrollY
    sep #$20
.a8
    lda ScrollXHiScreen
    cmp #$03
    beq ScrollYHeldByX10C5
    bcc ScrollYAtTop10C5
    cmp #$04
    beq ScrollYSlideBy410C5
    cmp #$05
    beq ScrollYSlideBy8410C5
    cmp #$06
    beq ScrollYAtBottom10C5
    lda ScrollY
    sta ScrollYOffset
    rts

; @original ScrollYHeldByX10C5 6F:A859
; WHAT IT DOES: ScrollYHeldByX's copy in the program at 10C5, its camera module $390 on.
; HOW: ScrollYHeldByX's body.
; Entry, exit: as ScrollYHeldByX.
ScrollYHeldByX10C5:
.a8
.i8
    lda ScrollX
    cmp #$F8
    bcs ScrollYSlideDown10C5

; @original ScrollYAtTop10C5 6F:A860
; WHAT IT DOES: ScrollYAtTop's copy in the program at 10C5, its camera module $390 on.
; HOW: ScrollYAtTop's body.
; ScrollY (layer 0) is cleared by one 16-bit STZ.
; Entry, exit: as ScrollYAtTop.
ScrollYAtTop10C5:
.a8
.i8
    rep #$20
.a16
    stz ScrollY
    sep #$20
.a8
    stz ScrollYOffset
    stz ScrollYHiScreen
    rts

; @original ScrollYSlideDown10C5 6F:A86D
; WHAT IT DOES: ScrollYSlideDown's copy in the program at 10C5, its camera module $390 on.
; HOW: ScrollYSlideDown's body.
; ScrollY (layer 0) is the byte value zero-extended, one 16-bit store (the original stores the low byte and clears the high byte); N, Z, A differ and the routine returns.
; Entry, exit: as ScrollYSlideDown.
ScrollYSlideDown10C5:
.a8
.i8
    sec
    sbc #$F8
    lsr a
    sta ScrollYOffset
    rep #$20
.a16
    and #$00FF
    sta ScrollY
    sep #$20
.a8
    stz ScrollYHiScreen
    rts

; @original ScrollYAtBottom10C5 6F:A87E
; WHAT IT DOES: ScrollYAtBottom's copy in the program at 10C5, its camera module $390 on.
; HOW: ScrollYAtBottom's body.
; ScrollY (layer 0) = $0100 is one 16-bit store (A, N, Z differ; the routine returns).
; Entry, exit: as ScrollYAtBottom.
ScrollYAtBottom10C5:
.a8
.i8
    lda #$01
    sta ScrollYHiScreen
    rep #$20
.a16
    lda #$0100
    sta ScrollY
    sep #$20
.a8
    stz ScrollYOffset
    rts

; @original ScrollYSlideBy8410C5 6F:A88D
; WHAT IT DOES: ScrollYSlideBy84's copy in the program at 10C5, its camera module $390 on.
; HOW: ScrollYSlideBy84's body.
; ScrollY (layer 0) is the byte value zero-extended, one 16-bit store (the original stores the low byte and clears the high byte); N, Z, A differ and the routine returns.
; Entry, exit: as ScrollYSlideBy84.
ScrollYSlideBy8410C5:
.a8
.i8
    lda ScrollX
    cmp #$F8
    bcs ScrollYAtBottom10C5
    lsr a
    clc
    adc #$84
    sta ScrollYOffset
    rep #$20
.a16
    and #$00FF
    sta ScrollY
    sep #$20
.a8
    stz ScrollYHiScreen
    rts

; @original ScrollYSlideBy410C5 6F:A8A5
; WHAT IT DOES: ScrollYSlideBy4's copy in the program at 10C5, its camera module $390 on.
; HOW: ScrollYSlideBy4's body.
; ScrollY (layer 0) is the byte value zero-extended, one 16-bit store (the original stores the low byte and clears the high byte); N, Z, A differ and the routine returns.
; Entry, exit: as ScrollYSlideBy4.
ScrollYSlideBy410C5:
.a8
.i8
    lda ScrollX
    lsr a
    clc
    adc #$04
    sta ScrollYOffset
    rep #$20
.a16
    and #$00FF
    sta ScrollY
    sep #$20
.a8
    stz ScrollYHiScreen
    rts

; @original CameraMode1A10C5 6F:A8B9
; WHAT IT DOES: CameraMode1A's copy in the program at 10C5, its camera module $390 on.
; HOW: CameraMode1A's body with the module's addresses and returns moved.
; Entry, exit: as CameraMode1A.
CameraMode1A10C5:
.a8
.i8
    jsr CameraMode00KeepY10C5
    lda ScrollXHiScreen
    cmp #$07
    bne CameraMode1A10C5_at0
    jmp ScrollYHeldByX10C5
CameraMode1A10C5_at0:
    bcc ScrollYAtTop10C5
    cmp #$08
    beq ScrollYSlideBy410C5
    cmp #$09
    beq ScrollYSlideBy8410C5
    cmp #$0A
    beq ScrollYAtBottom10C5
    lda ScrollY
    sta ScrollYOffset
    rts

; @original CameraMode00KeepY10C5 6F:A8DA
; WHAT IT DOES: CameraMode00KeepY's copy in the program at 10C5, its camera module $390 on.
; HOW: CameraMode00KeepY's body with the module's addresses and returns moved.
; ScrollY (layer 0) is saved and restored as one 16-bit word.
; Entry, exit: as CameraMode00KeepY.
CameraMode00KeepY10C5:
.a8
.i8
    rep #$20
.a16
    lda ScrollY
    pha
    sep #$20
.a8
    lda ScrollYHiScreen
    pha
    jsr CameraMode0010C5
    pla
    sta ScrollYHiScreen
    rep #$20
.a16
    pla
    sta ScrollY
    sep #$20
.a8
    rts

; @original CameraMode0810C5 6F:A8F6
; WHAT IT DOES: CameraMode08's copy in the program at 10C5, its camera module $390 on.
; HOW: CameraMode08's body with the module's addresses and returns moved.
; Entry, exit: as CameraMode08.
CameraMode0810C5:
.a8
.i8
    lda #$08
    CLY_KEEP
    jsr CameraMode00Set10C5
    lda #$02
    sta ScrollYHiScreen+1
    stz ScrollY+3
    lda #$10
    sta ScrollColumnBlocks
    lda ScrollX
    sta ScrollStepX+3
    lda ScrollXHiScreen
    lsr a
    ror ScrollStepX+3
    lda ScrollStepX+3
    sec
    sbc ScrollX+2
    sta ScrollStepX+3
    stz ScrollStepX+2
    lda #$04
    sta ScrollColumnBlocks+1
    ldx #$01
    CALL AdvanceScrollXB
    jsr ColumnDue10C5
    stz ScrollYOffset
    rts

; @original CameraMode1D10C5 6F:A934
; WHAT IT DOES: CameraMode1D's copy in the program at 10C5, its camera module $390 on.
; HOW: CameraMode1D's body with the module's addresses and returns moved.
; Entry, exit: as CameraMode1D.
CameraMode1D10C5:
.a8
.i8
    lda #$08
    sta ScrollColumnBlocks
    CLA_KEEP
    sta ScrollY
    jsr CameraMode0010C5
    stz ScrollY
    lda #$08
    sta ScrollColumnBlocks
    lda ScrollXHiScreen
    inc a
    lsr a
    inc a
    sta ScrollX+3
    lda ScrollX
    ror a
    sta ScrollX+2
    rts

; @original CameraMode0E10C5 6F:A959
; WHAT IT DOES: CameraMode0E's copy in the program at 10C5, its camera module $390 on.
; HOW: CameraMode0E's body with the module's addresses and returns moved.
; Entry, exit: as CameraMode0E.
CameraMode0E10C5:
.a8
.i8
    lda #$08
    CLY_KEEP
    jsr CameraMode00Set10C5
    lda #$01
    sta ScrollYHiScreen+1
    sta ScrollY+3
    lda #$10
    sta ScrollColumnBlocks
    jsr ScrollStepXHalfOf0To110C5
    lda #$05
    sta ScrollColumnBlocks+1
    ldx #$01
    CALL AdvanceScrollXB
    jsr ColumnDue10C5
    stz ScrollYOffset
    rts

; @original CameraMode0910C5 6F:A980
; WHAT IT DOES: CameraMode09's copy in the program at 10C5, its camera module $390 on.
; HOW: CameraMode09's body with the module's addresses and returns moved.
; Entry, exit: as CameraMode09.
CameraMode0910C5:
.a8
.i8
    lda #$08
    CLY_KEEP
    jsr CameraMode00Set10C5
    stz ScrollY
    lda #$08
    sta ScrollColumnBlocks
    jsr ScrollStepXHalfOf0To110C5
    ldx #$01
    ldy #$02
    jsr ScrollStepXHalf10C5
    stz ScrollY+1
    lda #$01
    sta ScrollY+3
    sta ScrollY+5
    ldx #$01
    CALL AdvanceScrollXB
    inx
    CALL AdvanceScrollXB
    jsr ScrollYFromLevelWord10C5
    stz ScrollYOffset
    rts

; @original CameraMode0C10C5 6F:A9B3
; WHAT IT DOES: CameraMode0C's copy in the program at 10C5, its camera module $390 on.
; HOW: CameraMode0C's body with the module's addresses and returns moved.
; Entry, exit: as CameraMode0C.
CameraMode0C10C5:
.a8
.i8
    lda #$08
    sta ScrollColumnBlocks
    CLA_KEEP
    bra CameraBandsY10C5

; @original CameraMode0B10C5 6F:A9BB
; WHAT IT DOES: CameraMode0B's copy in the program at 10C5, its camera module $390 on.
; HOW: CameraMode0B's body with the module's addresses and returns moved.
; Entry, exit: as CameraMode0B.
CameraMode0B10C5:
.a8
.i8
    lda #$04
    bra CameraBandsBlocks10C5

; @original CameraMode0A10C5 6F:A9BF
; WHAT IT DOES: CameraMode0A's copy in the program at 10C5, its camera module $390 on.
; HOW: CameraMode0A's body with the module's addresses and returns moved.
; Entry, exit: as CameraMode0A.
CameraMode0A10C5:
.a8
.i8
    lda #$03

; @original CameraBandsBlocks10C5 6F:A9C1
; WHAT IT DOES: CameraBandsBlocks's copy in the program at 10C5, its camera module $390 on.
; HOW: CameraBandsBlocks's body with the module's addresses and returns moved.
; Entry, exit: as CameraBandsBlocks.
CameraBandsBlocks10C5:
.a8
.i8
    sta ScrollColumnBlocks
    lda #$60

; @original CameraBandsY10C5 6F:A9C6
; WHAT IT DOES: CameraBandsY's copy in the program at 10C5, its camera module $390 on.
; HOW: CameraBandsY's body with the module's addresses and returns moved.
; Entry, exit: as CameraBandsY.
CameraBandsY10C5:
.a8
.i8
    sta ScrollY
    jsr CameraMode0010C5
    stz ScrollY
    lda #$08
    sta ScrollColumnBlocks

; @original CameraParallaxSteps10C5 6F:A9D4
; WHAT IT DOES: CameraParallaxSteps's copy in the program at 10C5, its camera module $390 on.
; HOW: CameraParallaxSteps's body with the module's addresses and returns moved.
; The three parallax steps are ScrollStepX plus $0040, $0020 and $0010 as 16-bit adds (the high byte's ADC #0 chain is the carry; C, V, N as the original; Z, A differ and the next call or load sets them).
; Entry, exit: as CameraParallaxSteps.
CameraParallaxSteps10C5:
.a8
.i8
    jsr ScrollStepXHalfOf0To110C5
    rep #$20
.a16
    clc
    lda ScrollStepX+2
    adc #$0040
    sta ScrollStepX+8
    sep #$20
.a8
    ldx #$01
    ldy #$02
    jsr ScrollStepXHalf10C5
    rep #$20
.a16
    clc
    lda ScrollStepX+4
    adc #$0020
    sta ScrollStepX+10
    sep #$20
.a8
    ldx #$02
    ldy #$03
    jsr ScrollStepXHalf10C5
    rep #$20
.a16
    clc
    lda ScrollStepX+6
    adc #$0010
    sta ScrollStepX+12
    sep #$20
.a8

; @original CameraParallaxAdvance10C5 6F:AA15
; WHAT IT DOES: CameraParallaxAdvance's copy in the program at 10C5, its camera module $390 on.
; HOW: CameraParallaxAdvance's body with the module's addresses and returns moved.
; Entry, exit: as CameraParallaxAdvance.
CameraParallaxAdvance10C5:
.a8
.i8
    ldx #$01
    CALL AdvanceScrollXB
    inx
    CALL AdvanceScrollXB
    inx
    CALL AdvanceScrollXB
    inx
    CALL AdvanceScrollXB
    inx
    CALL AdvanceScrollXB
    inx
    JUMP AdvanceScrollXB

; @original CameraMode00Set10C5 6F:AA2E
; WHAT IT DOES: CameraMode00Set's copy in the program at 10C5, its camera module $390 on.
; HOW: CameraMode00Set's body with the module's addresses and returns moved.
; Entry, exit: as CameraMode00Set.
CameraMode00Set10C5:
.a8
.i8
    sta ScrollColumnBlocks
    sty ScrollY

; @original CameraMode0010C5 6F:AA34
; WHAT IT DOES: CameraMode00's copy in the program at 10C5, its camera module $390 on.
; HOW: CameraMode00's body with the module's addresses and returns moved.
; Entry, exit: as CameraMode00.
CameraMode0010C5:
.a8
.i8
    CLX_KEEP
    CALL AdvanceScrollXB
    CALL ScreenMapOfEntryB
    sta CameraScreenByte
    jmp ColumnDue10C5

; @original CameraMode0110C5 6F:AA3F
; WHAT IT DOES: CameraMode01's copy in the program at 10C5, its camera module $390 on.
; HOW: CameraMode01's body with the module's addresses and returns moved.
; Entry, exit: as CameraMode01.
CameraMode0110C5:
.a8
.i8
    CLX_KEEP
    CALL AdvanceScrollYB
    CALL ScreenMapOfEntryB
    sta CameraScreenByte
    jmp RowDueAt10C5

; @original CameraMode0210C5 6F:AA4A
; WHAT IT DOES: CameraMode02's copy in the program at 10C5, its camera module $390 on.
; HOW: CameraMode02's body with the module's addresses and returns moved.
; Entry, exit: as CameraMode02.
CameraMode0210C5:
.a8
.i8
    CLX_KEEP
    CALL AdvanceScrollXB
    CALL AdvanceScrollYB
    CALL ScreenMapOfEntryB
    sta CameraScreenByte
    txa
    asl a
    tay
    rep #$20
.a16
    lda ScrollStepX,y
    rol a
    rol a
    and #$0001
    tay
    sep #$20
.a8
    jsr ColumnDue10C5
    txa
    asl a
    tay
    rep #$20
.a16
    lda ScrollStepY,y
    rol a
    rol a
    and #$0001
    tay
    sep #$20
.a8
    jmp RowDueAt10C5

; @original ColumnDueLeft10C5 6F:AB14
; WHAT IT DOES: ColumnDueLeft's copy in the program at 10C5, its camera module $390 on.
; HOW: ColumnDueLeft's body with the module's addresses and returns moved.
; Entry, exit: as ColumnDueLeft.
ColumnDueLeft10C5:
.a8
.i8
    phx
    txa
    asl a
    tax
    lda ScrollBgx,x
    dec a
    sta <zTemp09
    lda ScrollX,x
    plx
    dec a
    eor <zTemp09
    and #$20
    bne ColumnDueLeft10C5_at0
    rts
ColumnDueLeft10C5_at0:
    bra DrawBlockColumn10C5

; @original ColumnDue10C5 6F:AB27
; WHAT IT DOES: ColumnDue's copy in the program at 10C5, its camera module $390 on.
; HOW: ColumnDue's body with the module's addresses and returns moved.
; Entry, exit: as ColumnDue.
ColumnDue10C5:
.a8
.i8
    tya
    beq ColumnDueLeft10C5
    phx
    txa
    asl a
    tax
    lda ScrollX,x
    eor ScrollBgx,x
    plx
    and #$20
    bne DrawBlockColumn10C5
    rts

; @original DrawBlockColumn10C5 6F:AB35
; WHAT IT DOES: DrawBlockColumn's copy in the program at 10C5, its camera module $390 on.
; HOW: DrawBlockColumn's body with the module's addresses and returns moved.
; Entry, exit: as DrawBlockColumn.
DrawBlockColumn10C5:
.a8
.i8
    lda ScrollColumnBlocks,x
    and #$7F
    sta <zTemp08
    CALL ScrollXPlusOffsetB
    phx
    txa
    asl a
    tax
    lda ScrollY,x
    plx
    sta <zTemp06
    lda ScrollYHiScreen,x
    sta <zTemp07
    lda ScrollColumnBlocks,x
    bpl DrawBlockColumn10C5_at0
    ldy #$01
    phx
    txa
    asl a
    tax
    lda ScrollY,x
    plx
    clc
    adc LayerPlaceOffsetsLo10C5,y
    sta <zTemp06
    lda ScrollYHiScreen,x
    adc LayerPlaceOffsetsHi10C5,y
    and #$0F
    sta <zTemp07
DrawBlockColumn10C5_at0:
    jsr BlockIndexForPlace10C5
DrawBlockColumn10C5_at3:
    XLD_IZY <zTemp04
    phy
    CALL CopyTileBlockToVram10C5
    ply
    dec <zTemp08
    bne DrawBlockColumn10C5_at1
    rts
DrawBlockColumn10C5_at1:
    tya
    clc
    adc #$08
    tay
    cmp #$40
    bcs DrawBlockColumn10C5_at2
    jsr BitmapBitShifted10C5
    bra DrawBlockColumn10C5_at3
DrawBlockColumn10C5_at2:
    lda <zTemp03
    sta <zTemp00
    lda <zTemp07
    inc a
    and #$0F
    sta <zTemp07
    CALL ScreenMapAtB
    CALL SelectBlockTablesL
    lda <zTemp02
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    tay
    jsr BitmapBitShifted10C5
    jmp DrawBlockColumn10C5_at3

; @original BlockIndexForPlace10C5 6F:ABCD
; WHAT IT DOES: BlockIndexForPlace's copy in the program at 10C5, its camera module $390 on.
; HOW: BlockIndexForPlace's body with the module's addresses and returns moved.
; The block index's two parts are the 16-bit places zTemp02-03 and zTemp06-07 shifted right 3 and 5 times (16-bit LSRs: the original's ROR/LSR chains through the high byte's low bit), masked or kept to the low byte; C, N, Z differ and the next load sets them.
; Entry, exit: as BlockIndexForPlace.
BlockIndexForPlace10C5:
.a8
.i8
    rep #$20
.a16
    lda <zTemp02
    lsr a
    lsr a
    lsr a
    and #$003C
    sta <zTemp10
    lda <zTemp06
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    sep #$20
.a8
    sta <zTemp11
    lda <zTemp03
    sta <zTemp00
    lda <zTemp07
    CALL ScreenMapAtB
    CALL SelectBlockTablesL
    lda <zTemp02
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    sta <zTemp00
    lda <zTemp06
    lsr a
    lsr a
    and #$38
    ora <zTemp00
    tay

; @original BitmapBitShifted10C5 6F:AC08
; WHAT IT DOES: BitmapBitShifted's copy in the program at 10C5, its camera module $390 on.
; HOW: BitmapBitShifted's body.
; Entry, exit: as BitmapBitShifted.
BitmapBitShifted10C5:
.a8
.i8
    phy
    tya
    lsr a
    lsr a
    lsr a
    and #$07
    tay
    XLD_IZY <zTemp0C
    sta <zTemp0E
    ply
    tya
    and #$07
    phx
    tax
    inx
BitmapBitShifted10C5_at0:
    lsr <zTemp0E
    dex
    bne BitmapBitShifted10C5_at0
    plx
    rts

; @original RowDueUp10C5 6F:AC44
; WHAT IT DOES: RowDueUp's copy in the program at 10C5, its camera module $390 on.
; HOW: RowDueUp's body with the module's addresses and returns moved.
; Entry, exit: as RowDueUp.
RowDueUp10C5:
.a8
.i8
    phx
    txa
    asl a
    tax
    lda ScrollBgy,x
    dec a
    sta <zTemp09
    lda ScrollY,x
    plx
    dec a
    eor <zTemp09
    and #$20
    bne RowDueUp10C5_at0
    rts
RowDueUp10C5_at0:
    bra DrawBlockRow10C5

; @original RowDueAt10C5 6F:AC57
; WHAT IT DOES: RowDueAt's copy in the program at 10C5, its camera module $390 on.
; HOW: RowDueAt's body with the module's addresses and returns moved.
; Entry, exit: as RowDueAt.
RowDueAt10C5:
.a8
.i8
    tya
    beq RowDueUp10C5
    phx
    txa
    asl a
    tax
    lda ScrollY,x
    eor ScrollBgy,x
    plx
    and #$20
    bne DrawBlockRow10C5
    rts

; @original DrawBlockRow10C5 6F:AC65
; WHAT IT DOES: DrawBlockRow's copy in the program at 10C5, its camera module $390 on.
; HOW: DrawBlockRow's body with the module's addresses and returns moved.
; Entry, exit: as DrawBlockRow.
DrawBlockRow10C5:
.a8
.i8
    lda ScrollColumnBlocks
    and #$7F
    sta <zTemp08
    CALL ScrollYPlusOffsetB
    phx
    txa
    asl a
    tax
    lda ScrollX,x
    plx
    sta <zTemp02
    lda ScrollXHiScreen,x
    sta <zTemp03
    lda ScrollColumnBlocks
    bpl DrawBlockRow10C5_at0
    ldy #$01
    phx
    txa
    asl a
    tax
    lda ScrollX,x
    plx
    clc
    adc LayerPlaceOffsetsLo10C5,y
    sta <zTemp02
    lda ScrollXHiScreen,x
    adc LayerPlaceOffsetsHi10C5,y
    and #$0F
    sta <zTemp03
DrawBlockRow10C5_at0:
    jsr BlockIndexForPlace10C5
DrawBlockRow10C5_at3:
    phy
    lda <zTemp10
    pha
    lda <zTemp11
    pha
    XLD_IZY <zTemp04
    CALL CopyTileBlockToVram10C5
    pla
    sta <zTemp11
    pla
    clc
    adc #$04
    and #$3F
    sta <zTemp10
    ply
    dec <zTemp08
    bne DrawBlockRow10C5_at1
    rts
DrawBlockRow10C5_at1:
    iny
    tya
    and #$07
    beq DrawBlockRow10C5_at2
    jsr BitmapBitShifted10C5
    bra DrawBlockRow10C5_at3
DrawBlockRow10C5_at2:
    lda <zTemp03
    inc a
    and #$0F
    sta <zTemp03
    sta <zTemp00
    lda <zTemp07
    CALL ScreenMapAtB
    CALL SelectBlockTablesL
    lda <zTemp06
    lsr a
    lsr a
    and #$38
    tay
    jsr BitmapBitShifted10C5
    jmp DrawBlockRow10C5_at3

; @original StageSetUpScroll10C5 6F:ACDC
; WHAT IT DOES: StageSetUpScroll's copy in the program at 10C5, its camera module $390 on.
; HOW: StageSetUpScroll's body with the module's addresses and returns moved.
; Entry, exit: as StageSetUpScroll.
StageSetUpScroll10C5:
.a8
.i8
    ldx #$00
    lda #$90
    sta ScrollColumnBlocks,x
    lda CameraMode
    cmp #$0D
    beq StageSetUpScroll10C5_at0
    cmp #$11
    bne StageSetUpScroll10C5_at1
StageSetUpScroll10C5_at0:
    lda #$05
    sta <zSetUpColumnsLeft
    bra StageSetUpScroll10C5_at2
StageSetUpScroll10C5_at1:
    lda #$0C
    sta <zSetUpColumnsLeft
    lda #$80
    jsr ScrollXAddWrap10C5
StageSetUpScroll10C5_at2:
    lda #$20
    sta ScrollStepX+1
StageSetUpScroll10C5_at3:
    CLY_KEEP
    jsr DrawBlockColumn10C5
    CALL AdvanceScrollXB
    dec <zSetUpColumnsLeft
    bne StageSetUpScroll10C5_at3
    CLY_KEEP
    jsr DrawBlockColumn10C5
    rts

; @original ScrollXAddWrap10C5 6F:AD10
; WHAT IT DOES: ScrollXAddWrap's copy in the program at 10C5, its camera module $390 on.
; HOW: ScrollXAddWrap's body.
; The addend plus ScrollX's low byte (carry out), then the screen byte ScrollXHiScreen plus $FE and that carry (kept in 0-15), make the word ScrollX = (screen byte : low byte), stored by one 16-bit store (XBA brings the low byte and the screen byte into A's two halves); A ends the screen byte and C the high add's carry, as the original (XBA keeps C); Y kept.
; Entry, exit: as ScrollXAddWrap.
ScrollXAddWrap10C5:
.a8
.i8
    phy
    pha
    txa
    asl a
    tay
    pla
    clc
    adc ScrollX,y
    xba
    lda ScrollXHiScreen,x
    adc #$FE
    and #$0F
    sta ScrollXHiScreen,x
    xba
    rep #$20
.a16
    sta ScrollX,y
    sep #$20
.a8
    xba
    YKEEP
    rts

; @original StageSetUpScrollByEffect10C5 6F:AD41
; WHAT IT DOES: StageSetUpScrollByEffect's copy in the program at 10C5, its camera module $390 on.
; HOW: StageSetUpScrollByEffect's body with the module's addresses and returns moved.
; Entry, exit: as StageSetUpScrollByEffect.
StageSetUpScrollByEffect10C5:
.a8
.i8
    ldy <zRasterEffect
    lda EffectColumnBlocks10C5,y
    ldx #$00
    sta ScrollColumnBlocks,x
    lda #$C0
    jsr ScrollXAddWrap10C5
    cpy #$0F
    beq StageSetUpScrollByEffect10C5_at0
    cpy #$18
    beq StageSetUpScrollByEffect10C5_at1
    cpy #$0C
    bne StageSetUpScrollByEffect10C5_at2
StageSetUpScrollByEffect10C5_at1:
    lda #$10
    sta <zSetUpColumnsLeft
    bra StageSetUpScrollByEffect10C5_at3
StageSetUpScrollByEffect10C5_at0:
    lda #$10
    sta <zSetUpColumnsLeft
    bra StageSetUpScrollByEffect10C5_at4
StageSetUpScrollByEffect10C5_at2:
    cpy #$06
    beq StageSetUpScrollByEffect10C5_at3
    cpy #$07
    beq StageSetUpScrollByEffect10C5_at3
    cpy #$10
    beq StageSetUpScrollByEffect10C5_at3
StageSetUpScrollByEffect10C5_at4:
    inc ScrollYHiScreen,x
StageSetUpScrollByEffect10C5_at3:
    lda #$0F
    sta <zSetUpColumnsLeft
    jmp StageSetUpScroll10C5_at2

; ---- the camera module of the stage program at sector 12D5 ----
; @disc load stage 12 0
; @disc code CameraModes12D5 6F:A46F 30 pick=A4CE:CameraMode1B12D5,A4F0:CameraMode1912D5,A584:CameraMode1712D5,A599:CameraMode1612D5,A5AD:CameraMode1512D5,A5F8:CameraMode1412D5,A60E:CameraMode1312D5,A67E:CameraMode1212D5,A716:CameraMode1112D5,A71D:CameraMode1012D5,A74E:CameraMode0F12D5,A774:CameraMode0D12D5,A77F:CameraMode0312D5,A7D4:CameraMode1C12D5,A7F0:CameraMode0412D5,A800:CameraMode0612D5,A81B:CameraMode0712D5,A8B2:CameraMode1A12D5,A8EF:CameraMode0812D5,A92D:CameraMode1D12D5,A952:CameraMode0E12D5,A979:CameraMode0912D5,A9AC:CameraMode0C12D5,A9B4:CameraMode0B12D5,A9B8:CameraMode0A12D5,AA2D:CameraMode0012D5,AA38:CameraMode0112D5,AA43:CameraMode0212D5
; @disc bytes LayerPlaceOffsetsLo12D5 6F:AB09 2
; @disc bytes LayerPlaceOffsetsHi12D5 6F:AB0B 2
; @disc bytes LayerPlaceOffsetsLoAlt12D5 6F:AB07 2
; @disc bytes EffectColumnBlocks12D5 6F:AD1D 29
; @disc bytes AdvanceScrollSigns12D5 6F:AAB0 2

; @original ScrollSpeedsFromBands12D5 6F:A3FC
; WHAT IT DOES: ScrollSpeedsFromBands's copy in the program at 12D5, its camera module $389 on.
; HOW: ScrollSpeedsFromBands's body.
; Each layer's speed is the low byte of ScrollX (ScrollY) less that of ScrollBgx (ScrollBgy): the speed arrays hold one byte, so these are 8-bit reads of the words' low bytes; the slot doubled in Y once a layer, Y pushed and pulled back (YKEEP: A and the flags kept).
; Entry, exit: as ScrollSpeedsFromBands.
ScrollSpeedsFromBands12D5:
.a8
.i8
    phy
    ldx #$07
ScrollSpeedsFromBands12D5_at0:
    txa
    asl a
    tay
    lda ScrollX,y
    sec
    sbc ScrollBgx,y
    sta ScrollSpeedX,x
    lda ScrollY,y
    sec
    sbc ScrollBgy,y
    sta ScrollSpeedY,x
    dex
    bpl ScrollSpeedsFromBands12D5_at0
    YKEEP
    rts

; @original CameraStep12D5 6F:A416
; WHAT IT DOES: CameraStep's copy in the program at 12D5, its camera module $389 on.
; HOW: CameraStep's body with the module's addresses and returns moved.
; The player's OBJ_Y gets the negated Y speed (a signed byte, sign-extended to 16 bits) by one 16-bit add (C, V, N as the original; Z differs; XBA makes A the sum's high byte again, with N and Z from it). zTemp00, the original's scratch sign byte, is no longer written.
; Entry, exit: as CameraStep.
CameraStep12D5:
.a8
.i8
    CALL ClearScrollSpeedsC
    jsr StageCameraModeDispatch12D5
    jsr ScrollSpeedsFromBands12D5
    lda CameraMode
    cmp #$04
    beq CameraStep12D5_at0
    cmp #$05
    beq CameraStep12D5_at0
    cmp #$07
    beq CameraStep12D5_at0
    cmp #$09
    beq CameraStep12D5_at0
    cmp #$0D
    beq CameraStep12D5_at0
    cmp #$13
    beq CameraStep12D5_at0
    cmp #$15
    beq CameraStep12D5_at0
    cmp #$16
    beq CameraStep12D5_at0
    cmp #$1C
    beq CameraStep12D5_at0
    rts
CameraStep12D5_at0:
    lda ScrollSpeedY
    eor #$FF
    inc a
    tay
    rep #$20
.a16
    and #$00FF
    eor #$0080
    sec
    sbc #$0080
    clc
    adc OBJ_Y
    sta OBJ_Y
    sep #$20
.a8
    xba
    rts

; @original StageCameraModeDispatch12D5 6F:A464
; WHAT IT DOES: StageCameraModeDispatch's copy in the program at 12D5, its camera module $389 on.
; HOW: StageCameraModeDispatch's body with the module's addresses and returns moved.
; Entry, exit: as StageCameraModeDispatch.
StageCameraModeDispatch12D5:
.a8
.i8
    lda CameraMode
    asl a
    bcc StageCameraModeDispatch12D5_at0
    rts
StageCameraModeDispatch12D5_at0:
    tax
    jmp (CameraModes12D5,x)

; @original ScrollYFromLevelWord12D5 6F:A4AB
; WHAT IT DOES: ScrollYFromLevelWord's copy in the program at 12D5, its camera module $389 on.
; HOW: ScrollYFromLevelWord's body.
; ScrollY (layer 0) is one 16-bit copy of the level word RasterWaterWanted-LevelYHi (A, N, Z differ; the dispatcher reads none).
; Entry, exit: as ScrollYFromLevelWord.
ScrollYFromLevelWord12D5:
.a8
.i8
    rep #$20
.a16
    lda RasterWaterWanted
    sta ScrollY
    sep #$20
.a8
    rts

; @original ScrollStepXHalfOf0To112D5 6F:A4B8
; WHAT IT DOES: ScrollStepXHalfOf0To1's copy in the program at 12D5, its camera module $389 on.
; HOW: ScrollStepXHalfOf0To1's body.
; Entry, exit: as ScrollStepXHalfOf0To1.
ScrollStepXHalfOf0To112D5:
.a8
.i8
    ldy #$01

; @original ScrollStepXHalfOf012D5 6F:A4BA
; WHAT IT DOES: ScrollStepXHalfOf0's copy in the program at 12D5, its camera module $389 on.
; HOW: ScrollStepXHalfOf0's body.
; Entry, exit: as ScrollStepXHalfOf0.
ScrollStepXHalfOf012D5:
.a8
.i8
    CLX_KEEP

; @original ScrollStepXHalf12D5 6F:A4BB
; WHAT IT DOES: ScrollStepXHalf's copy in the program at 12D5, its camera module $389 on.
; HOW: ScrollStepXHalf's body.
; The step is halved as a word (arithmetic right: CMP #$8000 puts the sign in C, then a 16-bit ROR of A): C is the bit shifted out as the original; A's low byte is the original's; N, Z differ and nothing reads them.
; Entry, exit: as ScrollStepXHalf.
; HOW (port): both slots doubled to reach the words (X and Y pushed and put back by XY_BACK); the shift is the original's: the high byte's sign into C, then ROR high, ROR low.
ScrollStepXHalf12D5:
.a8
.i8
    phx
    phy
    txa
    asl a
    tax
    tya
    asl a
    tay
    rep #$20
.a16
    lda ScrollStepX,x
    cmp #$8000
    ror a
    sta ScrollStepX,y
    sep #$20
.a8
    XY_BACK
    rts

; @original CameraMode1B12D5 6F:A4CE
; WHAT IT DOES: CameraMode1B's copy in the program at 12D5, its camera module $389 on.
; HOW: CameraMode1B's body with the module's addresses and returns moved.
; ScrollStepX of layer 1 = $FFC0 is one 16-bit store (A, N, Z differ; the next load sets A).
; Entry, exit: as CameraMode1B.
CameraMode1B12D5:
.a8
.i8
    lda #$08
    CLY_KEEP
    jsr CameraMode00Set12D5
    stz ScrollY
    lda #$08
    sta ScrollColumnBlocks
    lda #$BF
    sta ScrollY+2
    rep #$20
.a16
    lda #$FFC0
    sta ScrollStepX+2
    sep #$20
.a8
    ldx #$01
    JUMP AdvanceScrollXC

; @original CameraMode1912D5 6F:A4F0
; WHAT IT DOES: CameraMode19's copy in the program at 12D5, its camera module $389 on.
; HOW: CameraMode19's body with the module's addresses and returns moved.
; The three parallax steps are ScrollStepX less $0040, $0020 and $0010 as 16-bit subtracts (C, V, N as the original; Z, A differ; the next call or load sets them).
; Entry, exit: as CameraMode19.
CameraMode1912D5:
.a8
.i8
    lda #$03
    sta ScrollColumnBlocks
    lda #$40
    sta ScrollY
    jsr CameraMode0012D5
    stz ScrollY
    lda #$08
    sta ScrollColumnBlocks
    jsr ScrollStepXHalfOf0To112D5
    rep #$20
.a16
    sec
    lda ScrollStepX+2
    sbc #$0040
    sta ScrollStepX+8
    sep #$20
.a8
    ldx #$01
    ldy #$02
    jsr ScrollStepXHalf12D5
    rep #$20
.a16
    sec
    lda ScrollStepX+4
    sbc #$0020
    sta ScrollStepX+10
    sep #$20
.a8
    ldx #$02
    ldy #$03
    jsr ScrollStepXHalf12D5
    rep #$20
.a16
    sec
    lda ScrollStepX+6
    sbc #$0010
    sta ScrollStepX+12
    sep #$20
.a8
    lda #$06
    sta ScrollColumnBlocks+1
    lda #$C0
    sta ScrollY+2
    ldx #$01
    CALL AdvanceScrollXC
    jsr ColumnDue12D5
    stz ScrollY+2
    lda #$06
    sta ScrollColumnBlocks+2
    lda #$A0
    sta ScrollY+4
    ldx #$02
    CALL AdvanceScrollXC
    jsr ColumnDue12D5
    stz ScrollY+4
    ldx #$03
    CALL AdvanceScrollXC
    inx
    CALL AdvanceScrollXC
    inx
    CALL AdvanceScrollXC
    inx
    JUMP AdvanceScrollXC

; @original CameraMode1712D5 6F:A584
; WHAT IT DOES: CameraMode17's copy in the program at 12D5, its camera module $389 on.
; HOW: CameraMode17's body with the module's addresses and returns moved.
; Entry, exit: as CameraMode17.
CameraMode1712D5:
.a8
.i8
    CLX_KEEP
    CALL AdvanceScrollXC
    jsr ColumnDue12D5
    CLX_KEEP
    jsr AdvanceScrollY12D5
    jsr RowDueAt12D5
    lda ScrollY
    sta ScrollYOffset
    rts

; @original CameraMode1612D5 6F:A599
; WHAT IT DOES: CameraMode16's copy in the program at 12D5, its camera module $389 on.
; HOW: CameraMode16's body with the module's addresses and returns moved.
; Entry, exit: as CameraMode16.
CameraMode1612D5:
.a8
.i8
    lda ScrollX+1
    sta ScrollX+5
    TST_KEEP $03, <zWaveCounter
    bne CameraMode1512D5
    lda ScrollX+4
    inc a
    and #$3F
    sta ScrollX+4

; @original CameraMode1512D5 6F:A5AD
; WHAT IT DOES: CameraMode15's copy in the program at 12D5, its camera module $389 on.
; HOW: CameraMode15's body with the module's addresses and returns moved.
; ScrollY (layer 0) is cleared by one 16-bit STZ.
; Entry, exit: as CameraMode15.
CameraMode1512D5:
.a8
.i8
    jsr CameraWaterWave12D5
    rep #$20
.a16
    stz ScrollY
    sep #$20
.a8
    jsr CameraMode0012D5
    jsr ScrollYFromLevelWord12D5
    lda ScrollYHiScreen
    inc a
    and #$FE
    sta ScrollYHiScreen
    rts

; @original CameraWaterWave12D5 6F:A5C6
; WHAT IT DOES: CameraWaterWave's copy in the program at 12D5, its camera module $389 on.
; HOW: CameraWaterWave's body with the module's addresses and returns moved.
; The sine scale $0C00 (zTemp00-01) is one 16-bit store; the level word RasterWaterWanted-LevelYHi is the product's high byte (a signed byte, sign-extended to 16 bits) plus $000C by one 16-bit add (zTemp00, the original's scratch sign byte, is no longer written; C, V, N as the original's high-byte add; the byte store of the CameraWavePhase after it sets A).
; Entry, exit: as CameraWaterWave.
CameraWaterWave12D5:
.a8
.i8
    rep #$20
.a16
    lda #$0C00
    sta <zTemp00
    sep #$20
.a8
    lda CameraWavePhase
    clc
    adc #$C0
    CALL VecScaleBySine
    lda <zPlaneRowsLeft
    rep #$20
.a16
    and #$00FF
    eor #$0080
    sec
    sbc #$0080
    clc
    adc #$000C
    sta RasterWaterWanted
    sep #$20
.a8
    lda #$01
    clc
    adc CameraWavePhase
    sta CameraWavePhase
    rts

; @original CameraMode1412D5 6F:A5F8
; WHAT IT DOES: CameraMode14's copy in the program at 12D5, its camera module $389 on.
; HOW: CameraMode14's body with the module's addresses and returns moved.
; Entry, exit: as CameraMode14.
CameraMode1412D5:
.a8
.i8
    lda #$08
    CLY_KEEP
    jsr CameraMode00Set12D5
    stz ScrollY
    lda #$08
    sta ScrollColumnBlocks
    lda #$01
    sta ScrollY+9
    jmp CameraParallaxSteps12D5

; @original CameraMode1312D5 6F:A60E
; WHAT IT DOES: CameraMode13's copy in the program at 12D5, its camera module $389 on.
; HOW: CameraMode13's body with the module's addresses and returns moved.
; The three step sums are 16-bit adds of ScrollStepX words ($0010 added to the second before it is stored; the original stored it and added again, which gives the same word); C, V, N as the original's last add; Z, A differ and the next load sets them.
; Entry, exit: as CameraMode13.
CameraMode1312D5:
.a8
.i8
    ldy #$03
    jsr ScrollStepXHalfOf012D5
    ldx #$03
    ldy #$04
    jsr ScrollStepXHalf12D5
    ldx #$04
    ldy #$05
    jsr ScrollStepXHalf12D5
    rep #$20
.a16
    clc
    lda ScrollStepX+8
    adc ScrollStepX+10
    sta ScrollStepX+4
    clc
    lda ScrollStepX+6
    adc ScrollStepX+10
    clc
    adc #$0010
    sta ScrollStepX+2
    sep #$20
.a8
    lda #$03
    ldy #$A0
    jsr CameraMode00Set12D5
    ldx #$02
    lda #$05
    sta ScrollColumnBlocks+2
    CALL AdvanceScrollXC
    jsr ColumnDue12D5
    jsr ScrollYFromLevelWord12D5
    lda #$01
    sta ScrollY+1
    lda ScrollY
    sta ScrollY+4
    ldx #$01
    JUMP AdvanceScrollXC

; @original CameraMode1212D5 6F:A67E
; WHAT IT DOES: CameraMode12's copy in the program at 12D5, its camera module $389 on.
; HOW: CameraMode12's body with the module's addresses and returns moved.
; ScrollStepX words are added and stored by 16-bit adds (two layers' step plus the offset word twice; the offset word is then cleared by one 16-bit STZ) and ScrollY of layer 1 = $013F is one 16-bit store; C, V, N as the original's last add; Z, A differ and the next load sets them.
; Entry, exit: as CameraMode12.
CameraMode1212D5:
.a8
.i8
    rep #$20
.a16
    clc
    lda ScrollStepX
    adc ScrollStepX+12
    sta ScrollStepX+6
    clc
    adc ScrollStepX+12
    sta ScrollStepX+8
    stz ScrollStepX+12
    sep #$20
.a8
    jsr ScrollStepXHalfOf0To112D5
    rep #$20
.a16
    lda #$013F
    sta ScrollY+2
    sep #$20
.a8
    ldx #$01
    ldy #$05
    jsr ScrollStepXHalf12D5
    ldx #$05
    ldy #$02
    jsr ScrollStepXHalf12D5
    rep #$20
.a16
    clc
    lda ScrollStepX+10
    adc ScrollStepX+4
    sta ScrollStepX+4
    sep #$20
.a8
    lda #$02
    ldy #$C0
    jsr CameraMode00Set12D5
    ldx #$03
    lda #$04
    sta ScrollColumnBlocks+3
    lda #$40
    sta ScrollY+6
    CALL AdvanceScrollXC
    jsr ColumnDue12D5
    lda #$47
    sta ScrollY+6
    ldx #$01
    CALL AdvanceScrollXC
    ldx #$04
    CALL AdvanceScrollXC
    ldx #$02
    lda #$02
    sta ScrollColumnBlocks+2
    stz ScrollY
    CALL AdvanceScrollXC
    jmp ColumnDue12D5

; @original CameraMode1112D5 6F:A716
; WHAT IT DOES: CameraMode11's copy in the program at 12D5, its camera module $389 on.
; HOW: CameraMode11's body with the module's addresses and returns moved.
; Entry, exit: as CameraMode11.
CameraMode1112D5:
.a8
.i8
    CLX_KEEP
    CALL AdvanceScrollXC
    jmp CameraParallaxSteps12D5

; @original CameraMode1012D5 6F:A71D
; WHAT IT DOES: CameraMode10's copy in the program at 12D5, its camera module $389 on.
; HOW: CameraMode10's body with the module's addresses and returns moved.
; Entry, exit: as CameraMode10.
CameraMode1012D5:
.a8
.i8
    lda #$08
    CLY_KEEP
    jsr CameraMode00Set12D5
    stz ScrollY
    lda #$08
    sta ScrollColumnBlocks
    jsr ScrollStepXHalfOf0To112D5
    lda #$80
    sta ScrollStepX+8
    ldx #$01
    ldy #$02
    jsr ScrollStepXHalf12D5
    lda #$40
    sta ScrollStepX+10
    ldx #$02
    ldy #$03
    jsr ScrollStepXHalf12D5
    lda #$20
    sta ScrollStepX+12
    jmp CameraParallaxAdvance12D5

; @original CameraMode0F12D5 6F:A74E
; WHAT IT DOES: CameraMode0F's copy in the program at 12D5, its camera module $389 on.
; HOW: CameraMode0F's body with the module's addresses and returns moved.
; Entry, exit: as CameraMode0F.
CameraMode0F12D5:
.a8
.i8
    CLX_KEEP
    CALL AdvanceScrollXC
    jsr ScrollYFromLevelWord12D5
    stz ScrollYOffset
    lda #$40
    sta ScrollStepX+4
    lda #$01
    sta ScrollStepX+7
    lda #$04
    sta ScrollStepX+9
    lda #$08
    sta ScrollStepX+11
    lda #$0A
    sta ScrollStepX+13
    jmp CameraParallaxAdvance12D5

; @original CameraMode0D12D5 6F:A774
; WHAT IT DOES: CameraMode0D's copy in the program at 12D5, its camera module $389 on.
; HOW: CameraMode0D's body with the module's addresses and returns moved.
; Entry, exit: as CameraMode0D.
CameraMode0D12D5:
.a8
.i8
    CLX_KEEP
    CALL AdvanceScrollXC
    jsr ScrollYFromLevelWord12D5
    stz ScrollYOffset
    rts

; @original CameraMode0312D5 6F:A77F
; WHAT IT DOES: CameraMode03's copy in the program at 12D5, its camera module $389 on.
; HOW: CameraMode03's body with the module's addresses and returns moved.
; ScrollStepX of layer 2 is the sum of two step words by one 16-bit add; ScrollX of layer 1 is layer 0's ScrollX shifted right once as a word (16-bit LSR; the original's LSR/ROR chain); ScrollY of layer 1 = $0100 is one 16-bit store. C of the shift as the original; N differs (always 0) and Z differs; nothing reads them.
; Entry, exit: as CameraMode03.
CameraMode0312D5:
.a8
.i8
    lda #$01
    ldy #$C0
    jsr CameraMode00Set12D5
    stz ScrollY
    lda #$08
    sta ScrollColumnBlocks
    ldy #$03
    jsr ScrollStepXHalfOf012D5
    ldx #$03
    ldy #$04
    jsr ScrollStepXHalf12D5
    rep #$20
.a16
    clc
    lda ScrollStepX+6
    adc ScrollStepX+8
    sta ScrollStepX+4
    sep #$20
.a8
    lda #$06
    sta ScrollColumnBlocks+2
    ldx #$02
    CALL AdvanceScrollXC
    jsr ColumnDue12D5
    rep #$20
.a16
    lda ScrollX
    lsr a
    sta ScrollX+2
    sep #$20
.a8
    rep #$20
.a16
    lda #$0100
    sta ScrollY+2
    sep #$20
.a8
    stz ScrollYOffset
    rts

; @original CameraMode1C12D5 6F:A7D4
; WHAT IT DOES: CameraMode1C's copy in the program at 12D5, its camera module $389 on.
; HOW: CameraMode1C's body with the module's addresses and returns moved.
; Entry, exit: as CameraMode1C.
CameraMode1C12D5:
.a8
.i8
    stz ScrollY
    lda #$01
    sta ScrollY+1
    jsr CameraMode0012D5
    lda RasterWaterWanted
    ora LevelYHi
    beq CameraMode1C12D5_at0
    jsr ScrollYFromLevelWord12D5
CameraMode1C12D5_at0:
    lda #$01
    sta ScrollYOffset
    rts

; @original CameraMode0412D5 6F:A7F0
; WHAT IT DOES: CameraMode04's copy in the program at 12D5, its camera module $389 on.
; HOW: CameraMode04's body with the module's addresses and returns moved.
; ScrollY (layer 0) is cleared by one 16-bit STZ.
; Entry, exit: as CameraMode04.
CameraMode0412D5:
.a8
.i8
    rep #$20
.a16
    stz ScrollY
    sep #$20
.a8
    jsr CameraMode0012D5
    jsr ScrollYFromLevelWord12D5
    stz ScrollYOffset
    rts

; @original CameraMode0612D5 6F:A800
; WHAT IT DOES: CameraMode06's copy in the program at 12D5, its camera module $389 on.
; HOW: CameraMode06's body with the module's addresses and returns moved.
; ScrollX of layer 1 is layer 0's ScrollX shifted right once as a word (16-bit LSR; the original's LSR/ROR chain); N, Z differ and nothing reads them.
; Entry, exit: as CameraMode06.
CameraMode0612D5:
.a8
.i8
    lda ScrollX+2
    sta ScrollBgx+2
    jsr CameraMode0012D5
    rep #$20
.a16
    lda ScrollX
    lsr a
    sta ScrollX+2
    sep #$20
.a8
    stz ScrollYOffset
    rts

; @original CameraMode0712D5 6F:A81B
; WHAT IT DOES: CameraMode07's copy in the program at 12D5, its camera module $389 on.
; HOW: CameraMode07's body with the module's addresses and returns moved.
; ScrollY (layer 0) is saved and restored as one 16-bit word.
; Entry, exit: as CameraMode07.
CameraMode0712D5:
.a8
.i8
    rep #$20
.a16
    lda ScrollY
    pha
    sep #$20
.a8
    lda ScrollYHiScreen
    pha
    jsr CameraMode0012D5
    pla
    sta ScrollYHiScreen
    rep #$20
.a16
    pla
    sta ScrollY
    sep #$20
.a8
    lda ScrollXHiScreen
    cmp #$03
    beq ScrollYHeldByX12D5
    bcc ScrollYAtTop12D5
    cmp #$04
    beq ScrollYSlideBy412D5
    cmp #$05
    beq ScrollYSlideBy8412D5
    cmp #$06
    beq ScrollYAtBottom12D5
    lda ScrollY
    sta ScrollYOffset
    rts

; @original ScrollYHeldByX12D5 6F:A852
; WHAT IT DOES: ScrollYHeldByX's copy in the program at 12D5, its camera module $389 on.
; HOW: ScrollYHeldByX's body.
; Entry, exit: as ScrollYHeldByX.
ScrollYHeldByX12D5:
.a8
.i8
    lda ScrollX
    cmp #$F8
    bcs ScrollYSlideDown12D5

; @original ScrollYAtTop12D5 6F:A859
; WHAT IT DOES: ScrollYAtTop's copy in the program at 12D5, its camera module $389 on.
; HOW: ScrollYAtTop's body.
; ScrollY (layer 0) is cleared by one 16-bit STZ.
; Entry, exit: as ScrollYAtTop.
ScrollYAtTop12D5:
.a8
.i8
    rep #$20
.a16
    stz ScrollY
    sep #$20
.a8
    stz ScrollYOffset
    stz ScrollYHiScreen
    rts

; @original ScrollYSlideDown12D5 6F:A866
; WHAT IT DOES: ScrollYSlideDown's copy in the program at 12D5, its camera module $389 on.
; HOW: ScrollYSlideDown's body.
; ScrollY (layer 0) is the byte value zero-extended, one 16-bit store (the original stores the low byte and clears the high byte); N, Z, A differ and the routine returns.
; Entry, exit: as ScrollYSlideDown.
ScrollYSlideDown12D5:
.a8
.i8
    sec
    sbc #$F8
    lsr a
    sta ScrollYOffset
    rep #$20
.a16
    and #$00FF
    sta ScrollY
    sep #$20
.a8
    stz ScrollYHiScreen
    rts

; @original ScrollYAtBottom12D5 6F:A877
; WHAT IT DOES: ScrollYAtBottom's copy in the program at 12D5, its camera module $389 on.
; HOW: ScrollYAtBottom's body.
; ScrollY (layer 0) = $0100 is one 16-bit store (A, N, Z differ; the routine returns).
; Entry, exit: as ScrollYAtBottom.
ScrollYAtBottom12D5:
.a8
.i8
    lda #$01
    sta ScrollYHiScreen
    rep #$20
.a16
    lda #$0100
    sta ScrollY
    sep #$20
.a8
    stz ScrollYOffset
    rts

; @original ScrollYSlideBy8412D5 6F:A886
; WHAT IT DOES: ScrollYSlideBy84's copy in the program at 12D5, its camera module $389 on.
; HOW: ScrollYSlideBy84's body.
; ScrollY (layer 0) is the byte value zero-extended, one 16-bit store (the original stores the low byte and clears the high byte); N, Z, A differ and the routine returns.
; Entry, exit: as ScrollYSlideBy84.
ScrollYSlideBy8412D5:
.a8
.i8
    lda ScrollX
    cmp #$F8
    bcs ScrollYAtBottom12D5
    lsr a
    clc
    adc #$84
    sta ScrollYOffset
    rep #$20
.a16
    and #$00FF
    sta ScrollY
    sep #$20
.a8
    stz ScrollYHiScreen
    rts

; @original ScrollYSlideBy412D5 6F:A89E
; WHAT IT DOES: ScrollYSlideBy4's copy in the program at 12D5, its camera module $389 on.
; HOW: ScrollYSlideBy4's body.
; ScrollY (layer 0) is the byte value zero-extended, one 16-bit store (the original stores the low byte and clears the high byte); N, Z, A differ and the routine returns.
; Entry, exit: as ScrollYSlideBy4.
ScrollYSlideBy412D5:
.a8
.i8
    lda ScrollX
    lsr a
    clc
    adc #$04
    sta ScrollYOffset
    rep #$20
.a16
    and #$00FF
    sta ScrollY
    sep #$20
.a8
    stz ScrollYHiScreen
    rts

; @original CameraMode1A12D5 6F:A8B2
; WHAT IT DOES: CameraMode1A's copy in the program at 12D5, its camera module $389 on.
; HOW: CameraMode1A's body with the module's addresses and returns moved.
; Entry, exit: as CameraMode1A.
CameraMode1A12D5:
.a8
.i8
    jsr CameraMode00KeepY12D5
    lda ScrollXHiScreen
    cmp #$07
    bne CameraMode1A12D5_at0
    jmp ScrollYHeldByX12D5
CameraMode1A12D5_at0:
    bcc ScrollYAtTop12D5
    cmp #$08
    beq ScrollYSlideBy412D5
    cmp #$09
    beq ScrollYSlideBy8412D5
    cmp #$0A
    beq ScrollYAtBottom12D5
    lda ScrollY
    sta ScrollYOffset
    rts

; @original CameraMode00KeepY12D5 6F:A8D3
; WHAT IT DOES: CameraMode00KeepY's copy in the program at 12D5, its camera module $389 on.
; HOW: CameraMode00KeepY's body with the module's addresses and returns moved.
; ScrollY (layer 0) is saved and restored as one 16-bit word.
; Entry, exit: as CameraMode00KeepY.
CameraMode00KeepY12D5:
.a8
.i8
    rep #$20
.a16
    lda ScrollY
    pha
    sep #$20
.a8
    lda ScrollYHiScreen
    pha
    jsr CameraMode0012D5
    pla
    sta ScrollYHiScreen
    rep #$20
.a16
    pla
    sta ScrollY
    sep #$20
.a8
    rts

; @original CameraMode0812D5 6F:A8EF
; WHAT IT DOES: CameraMode08's copy in the program at 12D5, its camera module $389 on.
; HOW: CameraMode08's body with the module's addresses and returns moved.
; Entry, exit: as CameraMode08.
CameraMode0812D5:
.a8
.i8
    lda #$08
    CLY_KEEP
    jsr CameraMode00Set12D5
    lda #$02
    sta ScrollYHiScreen+1
    stz ScrollY+3
    lda #$10
    sta ScrollColumnBlocks
    lda ScrollX
    sta ScrollStepX+3
    lda ScrollXHiScreen
    lsr a
    ror ScrollStepX+3
    lda ScrollStepX+3
    sec
    sbc ScrollX+2
    sta ScrollStepX+3
    stz ScrollStepX+2
    lda #$04
    sta ScrollColumnBlocks+1
    ldx #$01
    CALL AdvanceScrollXC
    jsr ColumnDue12D5
    stz ScrollYOffset
    rts

; @original CameraMode1D12D5 6F:A92D
; WHAT IT DOES: CameraMode1D's copy in the program at 12D5, its camera module $389 on.
; HOW: CameraMode1D's body with the module's addresses and returns moved.
; Entry, exit: as CameraMode1D.
CameraMode1D12D5:
.a8
.i8
    lda #$08
    sta ScrollColumnBlocks
    CLA_KEEP
    sta ScrollY
    jsr CameraMode0012D5
    stz ScrollY
    lda #$08
    sta ScrollColumnBlocks
    lda ScrollXHiScreen
    inc a
    lsr a
    inc a
    sta ScrollX+3
    lda ScrollX
    ror a
    sta ScrollX+2
    rts

; @original CameraMode0E12D5 6F:A952
; WHAT IT DOES: CameraMode0E's copy in the program at 12D5, its camera module $389 on.
; HOW: CameraMode0E's body with the module's addresses and returns moved.
; Entry, exit: as CameraMode0E.
CameraMode0E12D5:
.a8
.i8
    lda #$08
    CLY_KEEP
    jsr CameraMode00Set12D5
    lda #$01
    sta ScrollYHiScreen+1
    sta ScrollY+3
    lda #$10
    sta ScrollColumnBlocks
    jsr ScrollStepXHalfOf0To112D5
    lda #$05
    sta ScrollColumnBlocks+1
    ldx #$01
    CALL AdvanceScrollXC
    jsr ColumnDue12D5
    stz ScrollYOffset
    rts

; @original CameraMode0912D5 6F:A979
; WHAT IT DOES: CameraMode09's copy in the program at 12D5, its camera module $389 on.
; HOW: CameraMode09's body with the module's addresses and returns moved.
; Entry, exit: as CameraMode09.
CameraMode0912D5:
.a8
.i8
    lda #$08
    CLY_KEEP
    jsr CameraMode00Set12D5
    stz ScrollY
    lda #$08
    sta ScrollColumnBlocks
    jsr ScrollStepXHalfOf0To112D5
    ldx #$01
    ldy #$02
    jsr ScrollStepXHalf12D5
    stz ScrollY+1
    lda #$01
    sta ScrollY+3
    sta ScrollY+5
    ldx #$01
    CALL AdvanceScrollXC
    inx
    CALL AdvanceScrollXC
    jsr ScrollYFromLevelWord12D5
    stz ScrollYOffset
    rts

; @original CameraMode0C12D5 6F:A9AC
; WHAT IT DOES: CameraMode0C's copy in the program at 12D5, its camera module $389 on.
; HOW: CameraMode0C's body with the module's addresses and returns moved.
; Entry, exit: as CameraMode0C.
CameraMode0C12D5:
.a8
.i8
    lda #$08
    sta ScrollColumnBlocks
    CLA_KEEP
    bra CameraBandsY12D5

; @original CameraMode0B12D5 6F:A9B4
; WHAT IT DOES: CameraMode0B's copy in the program at 12D5, its camera module $389 on.
; HOW: CameraMode0B's body with the module's addresses and returns moved.
; Entry, exit: as CameraMode0B.
CameraMode0B12D5:
.a8
.i8
    lda #$04
    bra CameraBandsBlocks12D5

; @original CameraMode0A12D5 6F:A9B8
; WHAT IT DOES: CameraMode0A's copy in the program at 12D5, its camera module $389 on.
; HOW: CameraMode0A's body with the module's addresses and returns moved.
; Entry, exit: as CameraMode0A.
CameraMode0A12D5:
.a8
.i8
    lda #$03

; @original CameraBandsBlocks12D5 6F:A9BA
; WHAT IT DOES: CameraBandsBlocks's copy in the program at 12D5, its camera module $389 on.
; HOW: CameraBandsBlocks's body with the module's addresses and returns moved.
; Entry, exit: as CameraBandsBlocks.
CameraBandsBlocks12D5:
.a8
.i8
    sta ScrollColumnBlocks
    lda #$60

; @original CameraBandsY12D5 6F:A9BF
; WHAT IT DOES: CameraBandsY's copy in the program at 12D5, its camera module $389 on.
; HOW: CameraBandsY's body with the module's addresses and returns moved.
; Entry, exit: as CameraBandsY.
CameraBandsY12D5:
.a8
.i8
    sta ScrollY
    jsr CameraMode0012D5
    stz ScrollY
    lda #$08
    sta ScrollColumnBlocks

; @original CameraParallaxSteps12D5 6F:A9CD
; WHAT IT DOES: CameraParallaxSteps's copy in the program at 12D5, its camera module $389 on.
; HOW: CameraParallaxSteps's body with the module's addresses and returns moved.
; The three parallax steps are ScrollStepX plus $0040, $0020 and $0010 as 16-bit adds (the high byte's ADC #0 chain is the carry; C, V, N as the original; Z, A differ and the next call or load sets them).
; Entry, exit: as CameraParallaxSteps.
CameraParallaxSteps12D5:
.a8
.i8
    jsr ScrollStepXHalfOf0To112D5
    rep #$20
.a16
    clc
    lda ScrollStepX+2
    adc #$0040
    sta ScrollStepX+8
    sep #$20
.a8
    ldx #$01
    ldy #$02
    jsr ScrollStepXHalf12D5
    rep #$20
.a16
    clc
    lda ScrollStepX+4
    adc #$0020
    sta ScrollStepX+10
    sep #$20
.a8
    ldx #$02
    ldy #$03
    jsr ScrollStepXHalf12D5
    rep #$20
.a16
    clc
    lda ScrollStepX+6
    adc #$0010
    sta ScrollStepX+12
    sep #$20
.a8

; @original CameraParallaxAdvance12D5 6F:AA0E
; WHAT IT DOES: CameraParallaxAdvance's copy in the program at 12D5, its camera module $389 on.
; HOW: CameraParallaxAdvance's body with the module's addresses and returns moved.
; Entry, exit: as CameraParallaxAdvance.
CameraParallaxAdvance12D5:
.a8
.i8
    ldx #$01
    CALL AdvanceScrollXC
    inx
    CALL AdvanceScrollXC
    inx
    CALL AdvanceScrollXC
    inx
    CALL AdvanceScrollXC
    inx
    CALL AdvanceScrollXC
    inx
    JUMP AdvanceScrollXC

; @original CameraMode00Set12D5 6F:AA27
; WHAT IT DOES: CameraMode00Set's copy in the program at 12D5, its camera module $389 on.
; HOW: CameraMode00Set's body with the module's addresses and returns moved.
; Entry, exit: as CameraMode00Set.
CameraMode00Set12D5:
.a8
.i8
    sta ScrollColumnBlocks
    sty ScrollY

; @original CameraMode0012D5 6F:AA2D
; WHAT IT DOES: CameraMode00's copy in the program at 12D5, its camera module $389 on.
; HOW: CameraMode00's body with the module's addresses and returns moved.
; Entry, exit: as CameraMode00.
CameraMode0012D5:
.a8
.i8
    CLX_KEEP
    CALL AdvanceScrollXC
    jsr ScreenMapAtEntry12D5
    sta CameraScreenByte
    jmp ColumnDue12D5

; @original CameraMode0112D5 6F:AA38
; WHAT IT DOES: CameraMode01's copy in the program at 12D5, its camera module $389 on.
; HOW: CameraMode01's body with the module's addresses and returns moved.
; Entry, exit: as CameraMode01.
CameraMode0112D5:
.a8
.i8
    CLX_KEEP
    jsr AdvanceScrollY12D5
    jsr ScreenMapAtEntry12D5
    sta CameraScreenByte
    jmp RowDueAt12D5

; @original CameraMode0212D5 6F:AA43
; WHAT IT DOES: CameraMode02's copy in the program at 12D5, its camera module $389 on.
; HOW: CameraMode02's body with the module's addresses and returns moved.
; Entry, exit: as CameraMode02.
CameraMode0212D5:
.a8
.i8
    CLX_KEEP
    CALL AdvanceScrollXC
    jsr AdvanceScrollY12D5
    jsr ScreenMapAtEntry12D5
    sta CameraScreenByte
    txa
    asl a
    tay
    rep #$20
.a16
    lda ScrollStepX,y
    rol a
    rol a
    and #$0001
    tay
    sep #$20
.a8
    jsr ColumnDue12D5
    txa
    asl a
    tay
    rep #$20
.a16
    lda ScrollStepY,y
    rol a
    rol a
    and #$0001
    tay
    sep #$20
.a8
    jmp RowDueAt12D5

; @original ScreenMapAtEntry12D5 6F:AA63
; WHAT IT DOES: ScreenMapAtEntry's copy in the program at 12D5, its camera module $389 on.
; HOW: ScreenMapAtEntry's body.
; Entry, exit: as ScreenMapAtEntry.
ScreenMapAtEntry12D5:
.a8
.i8
    lda ScrollXHiScreen,x
    sta <zTemp00
    lda ScrollYHiScreen,x

; @original ScreenMapAt12D5 6F:AA6B
; WHAT IT DOES: ScreenMapAt's copy in the program at 12D5, its camera module $389 on.
; HOW: ScreenMapAt's body.
; Entry, exit: as ScreenMapAt.
; HOW (port): the original points zTemp00-01 at $3D00 + the offset; here at StageVramBuffer + the offset (the port's address of the same RAM), then reads the byte.
ScreenMapAt12D5:
.a8
.i8
    asl a
    asl a
    asl a
    asl a
    ora <zTemp00
    clc
    adc #$00
    sta <zTemp00
    rep #$20
.a16
    and #$00FF               ; the offset in the screen map (the original's pointer was $3D00 + the offset in zTemp00)
    clc
    adc #.loword(StageVramBuffer)     ; the port's address of that RAM (a pointer into RAM holds the native address)
    sta <zTemp00
    sep #$20
.a8
    lda (<zTemp00)
    rts

; @original AdvanceScrollY12D5 6F:AAB2
; WHAT IT DOES: AdvanceScrollY's copy in the program at 12D5, its camera module $389 on.
; HOW: AdvanceScrollY's body with the sign table moved ($AAB0).
; The sign bit of the step's high byte picks the sign table entry (16-bit ROLs of the step word); the step is added to the fraction and to ScrollY's two bytes with the carries in 8-bit, because the high byte's sum also goes to the separate ScrollYHiScreen byte array (the add of the sign byte and the carry is needed alone), so those stay byte accesses; the layer doubled in X, pushed and pulled back.
; Entry, exit: as AdvanceScrollY.
AdvanceScrollY12D5:
.a8
.i8
    txa
    asl a
    tay
    rep #$20
.a16
    lda ScrollStepY,y
    rol a
    rol a
    and #$0001
    tay
    sep #$20
.a8
    phx
    txa
    asl a
    tax
    lda ScrollStepY,x
    plx
    clc
    adc ScrollYFrac,x
    sta ScrollYFrac,x
    phx
    php
    txa
    asl a
    tax
    plp
    lda ScrollStepY+1,x
    adc ScrollY,x
    sta ScrollY,x
    lda #$00
    adc AdvanceScrollSigns12D5,y
    pha
    clc
    adc ScrollY+1,x
    sta ScrollY+1,x
    pla
    plx
    clc
    adc ScrollYHiScreen,x
    and #$0F
    sta ScrollYHiScreen,x
    rts

; @original ColumnDueLeft12D5 6F:AB0D
; WHAT IT DOES: ColumnDueLeft's copy in the program at 12D5, its camera module $389 on.
; HOW: ColumnDueLeft's body with the module's addresses and returns moved.
; Entry, exit: as ColumnDueLeft.
ColumnDueLeft12D5:
.a8
.i8
    phx
    txa
    asl a
    tax
    lda ScrollBgx,x
    dec a
    sta <zTemp09
    lda ScrollX,x
    plx
    dec a
    eor <zTemp09
    and #$20
    bne ColumnDueLeft12D5_at0
    rts
ColumnDueLeft12D5_at0:
    bra DrawBlockColumn12D5

; @original ColumnDue12D5 6F:AB20
; WHAT IT DOES: ColumnDue's copy in the program at 12D5, its camera module $389 on.
; HOW: ColumnDue's body with the module's addresses and returns moved.
; Entry, exit: as ColumnDue.
ColumnDue12D5:
.a8
.i8
    tya
    beq ColumnDueLeft12D5
    phx
    txa
    asl a
    tax
    lda ScrollX,x
    eor ScrollBgx,x
    plx
    and #$20
    bne DrawBlockColumn12D5
    rts

; @original DrawBlockColumn12D5 6F:AB2E
; WHAT IT DOES: DrawBlockColumn's copy in the program at 12D5, its camera module $389 on.
; HOW: DrawBlockColumn's body with the module's addresses and returns moved.
; Entry, exit: as DrawBlockColumn.
DrawBlockColumn12D5:
.a8
.i8
    lda ScrollColumnBlocks,x
    and #$7F
    sta <zTemp08
    CALL ScrollXPlusOffsetC
    phx
    txa
    asl a
    tax
    lda ScrollY,x
    plx
    sta <zTemp06
    lda ScrollYHiScreen,x
    sta <zTemp07
    lda ScrollColumnBlocks,x
    bpl DrawBlockColumn12D5_at0
    ldy #$01
    phx
    txa
    asl a
    tax
    lda ScrollY,x
    plx
    clc
    adc LayerPlaceOffsetsLo12D5,y
    sta <zTemp06
    lda ScrollYHiScreen,x
    adc LayerPlaceOffsetsHi12D5,y
    and #$0F
    sta <zTemp07
DrawBlockColumn12D5_at0:
    jsr BlockIndexForPlace12D5
DrawBlockColumn12D5_at3:
    XLD_IZY <zTemp04
    phy
    CALL CopyTileBlockToVram12D5
    ply
    dec <zTemp08
    bne DrawBlockColumn12D5_at1
    rts
DrawBlockColumn12D5_at1:
    tya
    clc
    adc #$08
    tay
    cmp #$40
    bcs DrawBlockColumn12D5_at2
    jsr BitmapBitShifted12D5
    bra DrawBlockColumn12D5_at3
DrawBlockColumn12D5_at2:
    lda <zTemp03
    sta <zTemp00
    lda <zTemp07
    inc a
    and #$0F
    sta <zTemp07
    jsr ScreenMapAt12D5
    CALL SelectBlockTablesN
    lda <zTemp02
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    tay
    jsr BitmapBitShifted12D5
    jmp DrawBlockColumn12D5_at3

; @original BlockIndexForPlace12D5 6F:ABC6
; WHAT IT DOES: BlockIndexForPlace's copy in the program at 12D5, its camera module $389 on.
; HOW: BlockIndexForPlace's body with the module's addresses and returns moved.
; The block index's two parts are the 16-bit places zTemp02-03 and zTemp06-07 shifted right 3 and 5 times (16-bit LSRs: the original's ROR/LSR chains through the high byte's low bit), masked or kept to the low byte; C, N, Z differ and the next load sets them.
; Entry, exit: as BlockIndexForPlace.
BlockIndexForPlace12D5:
.a8
.i8
    rep #$20
.a16
    lda <zTemp02
    lsr a
    lsr a
    lsr a
    and #$003C
    sta <zTemp10
    lda <zTemp06
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    sep #$20
.a8
    sta <zTemp11
    lda <zTemp03
    sta <zTemp00
    lda <zTemp07
    jsr ScreenMapAt12D5
    CALL SelectBlockTablesN
    lda <zTemp02
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    sta <zTemp00
    lda <zTemp06
    lsr a
    lsr a
    and #$38
    ora <zTemp00
    tay

; @original BitmapBitShifted12D5 6F:AC01
; WHAT IT DOES: BitmapBitShifted's copy in the program at 12D5, its camera module $389 on.
; HOW: BitmapBitShifted's body.
; Entry, exit: as BitmapBitShifted.
BitmapBitShifted12D5:
.a8
.i8
    phy
    tya
    lsr a
    lsr a
    lsr a
    and #$07
    tay
    XLD_IZY <zTemp0C
    sta <zTemp0E
    ply
    tya
    and #$07
    phx
    tax
    inx
BitmapBitShifted12D5_at0:
    lsr <zTemp0E
    dex
    bne BitmapBitShifted12D5_at0
    plx
    rts

; @original ScrollYPlusOffset12D5 6F:AC1B
; WHAT IT DOES: ScrollYPlusOffset's copy in the program at 12D5, its camera module $389 on.
; HOW: ScrollYPlusOffset's body with the offsets moved ($AB09).
; Entry, exit: as ScrollYPlusOffset.
ScrollYPlusOffset12D5:
.a8
.i8
    lda ScrollOffsetSwitch
    beq ScrollYPlusOffset12D5_at0
    phx
    txa
    asl a
    tax
    lda ScrollY,x
    plx
    clc
    adc LayerPlaceOffsetsLoAlt12D5,y
    bra ScrollYPlusOffset12D5_at1
ScrollYPlusOffset12D5_at0:
    phx
    txa
    asl a
    tax
    lda ScrollY,x
    plx
    clc
    adc LayerPlaceOffsetsLo12D5,y
ScrollYPlusOffset12D5_at1:
    sta <zTemp06
    lda ScrollYHiScreen,x
    adc LayerPlaceOffsetsHi12D5,y
    and #$0F
    sta <zTemp07
    rts

; @original RowDueUp12D5 6F:AC3D
; WHAT IT DOES: RowDueUp's copy in the program at 12D5, its camera module $389 on.
; HOW: RowDueUp's body with the module's addresses and returns moved.
; Entry, exit: as RowDueUp.
RowDueUp12D5:
.a8
.i8
    phx
    txa
    asl a
    tax
    lda ScrollBgy,x
    dec a
    sta <zTemp09
    lda ScrollY,x
    plx
    dec a
    eor <zTemp09
    and #$20
    bne RowDueUp12D5_at0
    rts
RowDueUp12D5_at0:
    bra DrawBlockRow12D5

; @original RowDueAt12D5 6F:AC50
; WHAT IT DOES: RowDueAt's copy in the program at 12D5, its camera module $389 on.
; HOW: RowDueAt's body with the module's addresses and returns moved.
; Entry, exit: as RowDueAt.
RowDueAt12D5:
.a8
.i8
    tya
    beq RowDueUp12D5
    phx
    txa
    asl a
    tax
    lda ScrollY,x
    eor ScrollBgy,x
    plx
    and #$20
    bne DrawBlockRow12D5
    rts

; @original DrawBlockRow12D5 6F:AC5E
; WHAT IT DOES: DrawBlockRow's copy in the program at 12D5, its camera module $389 on.
; HOW: DrawBlockRow's body with the module's addresses and returns moved.
; Entry, exit: as DrawBlockRow.
DrawBlockRow12D5:
.a8
.i8
    lda ScrollColumnBlocks
    and #$7F
    sta <zTemp08
    jsr ScrollYPlusOffset12D5
    phx
    txa
    asl a
    tax
    lda ScrollX,x
    plx
    sta <zTemp02
    lda ScrollXHiScreen,x
    sta <zTemp03
    lda ScrollColumnBlocks
    bpl DrawBlockRow12D5_at0
    ldy #$01
    phx
    txa
    asl a
    tax
    lda ScrollX,x
    plx
    clc
    adc LayerPlaceOffsetsLo12D5,y
    sta <zTemp02
    lda ScrollXHiScreen,x
    adc LayerPlaceOffsetsHi12D5,y
    and #$0F
    sta <zTemp03
DrawBlockRow12D5_at0:
    jsr BlockIndexForPlace12D5
DrawBlockRow12D5_at3:
    phy
    lda <zTemp10
    pha
    lda <zTemp11
    pha
    XLD_IZY <zTemp04
    CALL CopyTileBlockToVram12D5
    pla
    sta <zTemp11
    pla
    clc
    adc #$04
    and #$3F
    sta <zTemp10
    ply
    dec <zTemp08
    bne DrawBlockRow12D5_at1
    rts
DrawBlockRow12D5_at1:
    iny
    tya
    and #$07
    beq DrawBlockRow12D5_at2
    jsr BitmapBitShifted12D5
    bra DrawBlockRow12D5_at3
DrawBlockRow12D5_at2:
    lda <zTemp03
    inc a
    and #$0F
    sta <zTemp03
    sta <zTemp00
    lda <zTemp07
    jsr ScreenMapAt12D5
    CALL SelectBlockTablesN
    lda <zTemp06
    lsr a
    lsr a
    and #$38
    tay
    jsr BitmapBitShifted12D5
    jmp DrawBlockRow12D5_at3

; @original StageSetUpScroll12D5 6F:ACD5
; WHAT IT DOES: StageSetUpScroll's copy in the program at 12D5, its camera module $389 on.
; HOW: StageSetUpScroll's body with the module's addresses and returns moved.
; Entry, exit: as StageSetUpScroll.
StageSetUpScroll12D5:
.a8
.i8
    ldx #$00
    lda #$90
    sta ScrollColumnBlocks,x
    lda CameraMode
    cmp #$0D
    beq StageSetUpScroll12D5_at0
    cmp #$11
    bne StageSetUpScroll12D5_at1
StageSetUpScroll12D5_at0:
    lda #$05
    sta <zSetUpColumnsLeft
    bra StageSetUpScroll12D5_at2
StageSetUpScroll12D5_at1:
    lda #$0C
    sta <zSetUpColumnsLeft
    lda #$80
    jsr ScrollXAddWrap12D5
StageSetUpScroll12D5_at2:
    lda #$20
    sta ScrollStepX+1
StageSetUpScroll12D5_at3:
    CLY_KEEP
    jsr DrawBlockColumn12D5
    CALL AdvanceScrollXC
    dec <zSetUpColumnsLeft
    bne StageSetUpScroll12D5_at3
    CLY_KEEP
    jsr DrawBlockColumn12D5
    rts

; @original ScrollXAddWrap12D5 6F:AD09
; WHAT IT DOES: ScrollXAddWrap's copy in the program at 12D5, its camera module $389 on.
; HOW: ScrollXAddWrap's body.
; The addend plus ScrollX's low byte (carry out), then the screen byte ScrollXHiScreen plus $FE and that carry (kept in 0-15), make the word ScrollX = (screen byte : low byte), stored by one 16-bit store (XBA brings the low byte and the screen byte into A's two halves); A ends the screen byte and C the high add's carry, as the original (XBA keeps C); Y kept.
; Entry, exit: as ScrollXAddWrap.
ScrollXAddWrap12D5:
.a8
.i8
    phy
    pha
    txa
    asl a
    tay
    pla
    clc
    adc ScrollX,y
    xba
    lda ScrollXHiScreen,x
    adc #$FE
    and #$0F
    sta ScrollXHiScreen,x
    xba
    rep #$20
.a16
    sta ScrollX,y
    sep #$20
.a8
    xba
    YKEEP
    rts

; @original StageSetUpScrollByEffect12D5 6F:AD3A
; WHAT IT DOES: StageSetUpScrollByEffect's copy in the program at 12D5, its camera module $389 on.
; HOW: StageSetUpScrollByEffect's body with the module's addresses and returns moved.
; Entry, exit: as StageSetUpScrollByEffect.
StageSetUpScrollByEffect12D5:
.a8
.i8
    ldy <zRasterEffect
    lda EffectColumnBlocks12D5,y
    ldx #$00
    sta ScrollColumnBlocks,x
    lda #$C0
    jsr ScrollXAddWrap12D5
    cpy #$0F
    beq StageSetUpScrollByEffect12D5_at0
    cpy #$18
    beq StageSetUpScrollByEffect12D5_at1
    cpy #$0C
    bne StageSetUpScrollByEffect12D5_at2
StageSetUpScrollByEffect12D5_at1:
    lda #$10
    sta <zSetUpColumnsLeft
    bra StageSetUpScrollByEffect12D5_at3
StageSetUpScrollByEffect12D5_at0:
    lda #$10
    sta <zSetUpColumnsLeft
    bra StageSetUpScrollByEffect12D5_at4
StageSetUpScrollByEffect12D5_at2:
    cpy #$06
    beq StageSetUpScrollByEffect12D5_at3
    cpy #$07
    beq StageSetUpScrollByEffect12D5_at3
    cpy #$10
    beq StageSetUpScrollByEffect12D5_at3
StageSetUpScrollByEffect12D5_at4:
    inc ScrollYHiScreen,x
StageSetUpScrollByEffect12D5_at3:
    lda #$0F
    sta <zSetUpColumnsLeft
    jmp StageSetUpScroll12D5_at2

