; asm/rondo/system/raster.s converted for the SA-1 (the routines Stage 0 runs). Conventions: snes/game/player_input.s's head;
; snes/game/huc.inc.

.p816
.include "state.inc"
.include "huc.inc"

.export RasterStart, CopyBands7Down, CopyBands6Down, CopyBands4Down, CopyBands3Down, CopyBandsYFrom3, CopyBandsWaterDown, CopyBand1, CopyNoBands
.export RasterInterrupt, RasterEndBand1, RasterEndWorkBand, RasterEffect2, RasterEffect3, RasterEffect4, RasterEffect5, RasterEffect8Step0
.export RasterEffect8Step3, RasterEffect9, RasterEffect10, RasterEffect22


.segment "CODE"
.a8
.i8

; @original RasterStart 69:43FC
; WHAT IT DOES: At the frame's start, copies the bands this frame's effect uses.
; HOW: By effect number through a table of the copy's entries.
; Entry: nothing. Exit: as the copy; A the effect doubled and N, Z and C from that
; if the effect copies nothing. X the effect doubled. Y kept.
RasterStart:
.a8
.i8
    lda RasterEffectNow
    asl a
    tax
    jmp (RasterStartEntries,x)

; The copy entry of each raster effect, as the disc's table at $4404 holds it (gamedata.py checks its words).
RasterStartEntries:
    .addr CopyNoBands, CopyBand1, CopyBand1, CopyBandsYFrom3
    .addr CopyBand1, CopyBands3Down, CopyBands6Down, CopyBands6Down
    .addr CopyBands6Down, CopyBand1, CopyBand1, CopyNoBands
    .addr CopyBands6Down, CopyBands7Down, CopyBands4Down, CopyBandsWaterDown
    .addr CopyBands6Down, CopyBands6Down, CopyBandsWaterDown, CopyBands6Down
    .addr CopyBands6Down, CopyBands4Down, CopyBandsWaterDown, CopyNoBands
    .addr CopyBandsWaterDown, CopyNoBands, CopyNoBands, CopyNoBands
    .addr CopyBands3Down, CopyNoBands, CopyBands4Down, CopyBandsWaterDown

; @original CopyBands7Down 69:4444
; WHAT IT DOES: Copies the game's scroll to the frame's bands, for an effect using
; bands up to 7.
; HOW: Each band's X and Y as 16-bit words (band 7's X is one byte), down to band 1; the later entries start
; lower. The original's last byte loaded is the high byte of band 1's Y: CopyBand1 ends with XBA after the 16-bit
; run, which puts that high byte in A and sets N and Z from it.
; Entry: nothing. Exit: A the last byte, N and Z from it. X and Y kept.
CopyBands7Down:
.a8
.i8
    lda ScrollX+14
    sta ScrollBgx+14

; @original CopyBands6Down 69:444A
; WHAT IT DOES: Copies the game's scroll to the frame's bands, up to band 6.
; HOW: As CopyBands7Down.
; Entry and exit: as CopyBands7Down.
CopyBands6Down:
.a8
.i8
    rep #$20
    .a16
    lda ScrollX+12
    sta ScrollBgx+12
    lda ScrollY+12
    sta ScrollBgy+12
    lda ScrollX+10
    sta ScrollBgx+10
    lda ScrollY+10
    sta ScrollBgy+10
    sep #$20
    .a8

; @original CopyBands4Down 69:447A
; WHAT IT DOES: Copies the game's scroll to the frame's bands, up to band 4.
; HOW: As CopyBands7Down.
; Entry and exit: as CopyBands7Down.
CopyBands4Down:
.a8
.i8
    rep #$20
    .a16
    lda ScrollX+8
    sta ScrollBgx+8
    lda ScrollY+8
    sta ScrollBgy+8
    sep #$20
    .a8

; @original CopyBands3Down 69:4492
; WHAT IT DOES: Copies the game's scroll to the frame's bands, up to band 3.
; HOW: As CopyBands7Down.
; Entry and exit: as CopyBands7Down.
CopyBands3Down:
.a8
.i8
    rep #$20
    .a16
    lda ScrollX+6
    sta ScrollBgx+6
    sep #$20
    .a8

; @original CopyBandsYFrom3 69:449E
; WHAT IT DOES: Copies the game's scroll to the frame's bands: band 3's Y only, then
; from band 2 down.
; HOW: As CopyBands7Down.
; Entry and exit: as CopyBands7Down.
CopyBandsYFrom3:
.a8
.i8
    rep #$20
    .a16
    lda ScrollY+6
    sta ScrollBgy+6
    sep #$20
    .a8

; @original CopyBandsWaterDown 69:44AA
; WHAT IT DOES: Copies the game's scroll to the frame's bands from band 2 down, with the
; water line first.
; HOW: As CopyBands7Down.
; Entry and exit: as CopyBands7Down.
CopyBandsWaterDown:
.a8
.i8
    lda RasterWaterWanted
    sta RasterWaterLine
    rep #$20
    .a16
    lda ScrollX+4
    sta ScrollBgx+4
    lda ScrollY+4
    sta ScrollBgy+4
    sep #$20
    .a8

; @original CopyBand1 69:44C8
; WHAT IT DOES: Copies the game's scroll to the frame's band 1 alone.
; HOW: As CopyBands7Down.
; Entry and exit: as CopyBands7Down.
CopyBand1:
.a8
.i8
    rep #$20
    .a16
    lda ScrollX+2
    sta ScrollBgx+2
    lda ScrollY+2
    sta ScrollBgy+2
    sep #$20
    .a8
    xba

; @original CopyNoBands 69:44E0
; WHAT IT DOES: The effects with no band of their own copy nothing.
; HOW: Returns.
; Entry: nothing. Exit: everything kept.
CopyNoBands:
.a8
.i8
    rts

; The raster interrupt's routines below are converted where they only decide (the working band's scroll values and the line
; of the next band) and hand the video chip's half to the original's own routines by CALL: WriteBandScroll (a band's scroll
; to the chip), RasterBandThenLine and RasterSetNextLine (a band's scroll, then the next compare line), RasterDone (the
; interrupt's end). The other raster effects write the chip's registers inline and are listed in hw/raster.txt.
; Band b of ScrollBgx/ScrollBgy is the word at +2b; the working band is band 8 (+16).
; 16-bit: every band's X and Y copy is one word copy, a byte added into a Y word is one 16-bit ADC, a constant Y is one
; word store. The only reads after them are WriteBandScroll's and RasterBandThenLine's, which load A first; so the word's
; A, N and Z differences are dead. Byte-only: the Y low byte alone (effects 2, 3, 22 step 1) and Y high byte alone (effects 2, 8 step 0).

; @original RasterInterrupt 69:44E1
; WHAT IT DOES: A raster interrupt: runs this frame's effect.
; HOW: The effect number RasterEffectNow doubled indexes the table of the effects' entries (RasterEffects, the disc's words at
; $44E9, written by the build) and the word is jumped through. The doubling wraps in a byte as the original's; a number from 32
; to 127 reads past the table (the original read the code that follows it; the game stores 0 to $1D).
; Entry: from FrameInterrupt. Exit: to the frame interrupt's exit through the effect; A and X the effect doubled, C its top bit,
; N and Z from A.
; @disc code RasterEffects 69:44E9 32
RasterInterrupt:
.a8
.i8
    lda RasterEffectNow
    asl a
    tax
    jmp (RasterEffects,x)

; @original RasterEndBand1 69:4529
; WHAT IT DOES: A raster effect's last band: band 1's scroll, and no more lines.
; HOW: WriteBandScroll (hardware), then RasterDone. Effect 1 is this alone.
; Entry: raster interrupt. Exit: to the frame interrupt's exit.
RasterEndBand1:
.a8
.i8
    ldx #$01
RasterEndBand1_at0:
    CALL WriteBandScroll
    JUMP RasterDone

; @original RasterEndWorkBand 69:4532
; WHAT IT DOES: A raster effect's last band: the working band's scroll, and no more lines.
; HOW: WriteBandScroll, then RasterDone, as RasterEndBand1 with X 8.
; Entry: raster interrupt. Exit: to the frame interrupt's exit.
RasterEndWorkBand:
.a8
.i8
    ldx #$08
    bra RasterEndBand1_at0

; @original RasterEffect2 69:4536
; WHAT IT DOES: Raster effect 2: two bands, split at line $BF.
; HOW: Band 1, then band 0's X and Y high with Y low $7F.
; Entry: the raster interrupt. Exit: to the frame interrupt's exit (RasterDone), through RasterBandThenLine or RasterEndWorkBand.
RasterEffect2:
.a8
.i8
    lda RasterStep
    beq RasterEffect2_at0
    rep #$20
    .a16
    lda ScrollBgx
    sta ScrollBgx+16
    sep #$20
    .a8
    lda ScrollBgy+1
    sta ScrollBgy+17
    lda #$7F
    sta ScrollBgy+16
    jmp RasterEndWorkBand
RasterEffect2_at0:
    ldx #$01
    lda #$BF
    JUMP RasterBandThenLine

; @original RasterEffect3 69:455C
; WHAT IT DOES: Raster effect 3: three bands, the first split moving with half of band 3's Y scroll.
; HOW: The split's line comes from that scroll; the second band takes band 2 with its Y offset; the last, band 0.
; Entry: the raster interrupt. Exit: to the frame interrupt's exit (RasterDone), through RasterBandThenLine or RasterEndWorkBand.
RasterEffect3:
.a8
.i8
    lda RasterStep
    beq RasterEffect3_at0
    dec a
    beq RasterEffect3_at1
    rep #$20
    .a16
    lda ScrollBgx
    sta ScrollBgx+16
    sep #$20
    .a8
    lda #$BF
    sta ScrollBgy+16
    jmp RasterEndWorkBand
RasterEffect3_at0:
    ldx #$01
    lda ScrollBgy+6
    lsr a
    sta ScrollBgy+16
    lda #$AF
    sec
    sbc ScrollBgy+16
    JUMP RasterBandThenLine
RasterEffect3_at1:
    rep #$20
    .a16
    lda ScrollBgx+4
    sta ScrollBgx+16
    lda ScrollBgy+4
    clc
    adc #$006F
    sta ScrollBgy+16
    sep #$20
    .a8
    ldx #$08
    lda #$FF
    sec
    sbc ScrollBgy+6
    JUMP RasterBandThenLine

; @original RasterEffect4 69:45B1
; WHAT IT DOES: Raster effect 4: band 0's X with band 1's Y, in one step.
; HOW: Copies them to the working band.
; Entry: the raster interrupt. Exit: to the frame interrupt's exit (RasterDone), through RasterBandThenLine or RasterEndWorkBand.
RasterEffect4:
.a8
.i8
    rep #$20
    .a16
    lda ScrollBgx
    sta ScrollBgx+16
    lda ScrollBgy+2
    sta ScrollBgy+16
    sep #$20
    .a8
    jmp RasterEndWorkBand

; @original RasterEffect5 69:45CC
; WHAT IT DOES: Raster effect 5: four bands, split at lines $5F, $7F and $FF.
; HOW: Bands 1, 2 and 1 with their Y offsets, then band 0.
; Entry: the raster interrupt. Exit: to the frame interrupt's exit (RasterDone), through RasterBandThenLine or RasterEndWorkBand.
RasterEffect5:
.a8
.i8
    lda RasterStep
    beq RasterEffect5_at0
    dec a
    beq RasterEffect5_at1
    dec a
    beq RasterEffect5_at2
    rep #$20
    .a16
    lda ScrollBgx
    sta ScrollBgx+16
    lda ScrollBgy
    clc
    adc #$00BF
    sta ScrollBgy+16
    sep #$20
    .a8
    jmp RasterEndWorkBand
RasterEffect5_at0:
    ldx #$01
    lda #$5F
    JUMP RasterBandThenLine
RasterEffect5_at1:
    rep #$20
    .a16
    lda ScrollBgx+4
    sta ScrollBgx+16
    lda ScrollBgy+4
    clc
    adc #$001F
    sta ScrollBgy+16
    sep #$20
    .a8
    ldx #$08
    lda #$7F
    JUMP RasterBandThenLine
RasterEffect5_at2:
    rep #$20
    .a16
    lda ScrollBgx+2
    sta ScrollBgx+16
    lda ScrollBgy+2
    clc
    adc #$003F
    sta ScrollBgy+16
    sep #$20
    .a8
    ldx #$08
    lda #$FF
    JUMP RasterBandThenLine

; @original RasterEffect8Step0 69:473F
; WHAT IT DOES: Effect 8's first step: band 5 scrolled one line further, for the one band only.
; HOW: Raises its Y high byte around WriteBandScroll, and sets line $5F.
; Entry: the raster interrupt. Exit: to the frame interrupt's exit (RasterDone), through RasterBandThenLine or RasterEndWorkBand.
RasterEffect8Step0:
.a8
.i8
    inc ScrollBgy+11
    ldx #$05
    CALL WriteBandScroll
    dec ScrollBgy+11
    lda #$5F
    JUMP RasterSetNextLine

; @original RasterEffect8Step3 69:474F
; WHAT IT DOES: Effect 8's fourth step: band 0's X at Y $6F, and line $DF.
; HOW: Builds the working band and writes it.
; Entry: the raster interrupt. Exit: to the frame interrupt's exit (RasterDone), through RasterBandThenLine or RasterEndWorkBand.
RasterEffect8Step3:
.a8
.i8
    rep #$20
    .a16
    lda ScrollBgx
    sta ScrollBgx+16
    lda #$006F
    sta ScrollBgy+16
    sep #$20
    .a8
    ldx #$08
    lda #$DF
    JUMP RasterBandThenLine

; @original RasterEffect9 69:483D
; WHAT IT DOES: Raster effect 9: three bands, split at lines $7F and $BF.
; HOW: Band 0, band 1 at Y $13F, band 0 at Y $7F.
; Entry: the raster interrupt. Exit: to the frame interrupt's exit (RasterDone), through RasterBandThenLine or RasterEndWorkBand.
RasterEffect9:
.a8
.i8
    lda RasterStep
    beq RasterEffect9_at0
    dec a
    beq RasterEffect9_at1
    rep #$20
    .a16
    lda ScrollBgx
    sta ScrollBgx+16
    lda #$007F
    sta ScrollBgy+16
    sep #$20
    .a8
    jmp RasterEndWorkBand
RasterEffect9_at0:
    ldx #$00
    lda #$7F
    JUMP RasterBandThenLine
RasterEffect9_at1:
    rep #$20
    .a16
    lda ScrollBgx+2
    sta ScrollBgx+16
    lda #$013F
    sta ScrollBgy+16
    sep #$20
    .a8
    ldx #$08
    lda #$BF
    JUMP RasterBandThenLine

; @original RasterEffect10 69:487F
; WHAT IT DOES: Raster effect 10: three bands, split at lines $9F and $DF.
; HOW: Band 0, band 1 at Y $15F, band 0 at Y $9F.
; Entry: the raster interrupt. Exit: to the frame interrupt's exit (RasterDone), through RasterBandThenLine or RasterEndWorkBand.
RasterEffect10:
.a8
.i8
    lda RasterStep
    beq RasterEffect10_at0
    dec a
    beq RasterEffect10_at1
    rep #$20
    .a16
    lda ScrollBgx
    sta ScrollBgx+16
    lda #$009F
    sta ScrollBgy+16
    sep #$20
    .a8
    jmp RasterEndWorkBand
RasterEffect10_at0:
    ldx #$00
    lda #$9F
    JUMP RasterBandThenLine
RasterEffect10_at1:
    rep #$20
    .a16
    lda ScrollBgx+2
    sta ScrollBgx+16
    lda #$015F
    sta ScrollBgy+16
    sep #$20
    .a8
    ldx #$08
    lda #$DF
    JUMP RasterBandThenLine

; @original RasterEffect22 69:4DA4
; WHAT IT DOES: Raster effect 22: two bands: band 2 at Y $110 to line $67, band 0 after.
; HOW: Step 0 builds band 2 at Y $110 in the working band; the next takes band 0 with Y low $27 more than band 0's.
; Entry: the raster interrupt. Exit: to the frame interrupt's exit (RasterDone), through RasterBandThenLine or RasterEndWorkBand.
RasterEffect22:
.a8
.i8
    lda RasterStep
    bne RasterEffect22_at0
    rep #$20
    .a16
    lda #$0110
    sta ScrollBgy+16
    lda ScrollBgx+4
    sta ScrollBgx+16
    sep #$20
    .a8
    ldx #$08
    lda #$67
    JUMP RasterBandThenLine
RasterEffect22_at0:
    rep #$20
    .a16
    lda ScrollBgx
    sta ScrollBgx+16
    sep #$20
    .a8
    lda #$27
    clc
    adc ScrollBgy
    sta ScrollBgy+16
    stz ScrollBgy+17
    jmp RasterEndWorkBand
