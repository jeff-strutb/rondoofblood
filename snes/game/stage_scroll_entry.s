; asm/rondo/system/stage_scroll_entry.s converted for the SA-1: the stage scroll set-up that clears the scroll state and loads the entry (the copy in the overlay at
; sector 050E, stage 2). Conventions: snes/game/CONVENTIONS.md; snes/game/player_input.s head;
; snes/game/huc.inc.

.p816
.include "state.inc"

.export SetUpStageScrollTwice

.segment "CODE"
.a8
.i8

; The original's block move from KernelZeros (TAI): `len` bytes from `dest` cleared; A, X, Y and every flag kept.
.macro ZERO_BLOCK dest, len
.local zl
    php
    phx
    rep #$10
    .i16
    ldx #.loword(len-1)
zl: stz dest,x
    dex
    bpl zl
    sep #$10
    .i8
    plx
    plp
.endmacro

.macro ZERO_BLOCK_F dest, len
.local zl
    php
    pha
    phx
    rep #$10
    .i16
    lda #$00
    ldx #.loword(len-1)
zl: sta f:dest,x
    dex
    bpl zl
    sep #$10
    .i8
    plx
    pla
    plp
.endmacro

; @disc load stage 2
; @disc bytes EffectSecondSetUp 6B:88CE 30
; @original SetUpStageScrollTwice 6B:88FB
; WHAT IT DOES: Sets up the stage's scroll from the section's record: keeps the camera's X for the entry, clears
; the scroll state, loads the entry and sets up the scroll; for a raster effect with a second set up, does it again
; for the second plane; then clears the state once more and goes on into the entry load.
; HOW: Block clears, then LoadStageEntry ($8952) around MapOverlayBank7, StageSetUpScroll and
; StageSetUpScrollByEffect in the overlay.
; Entry: zField83 the section. Exit: as LoadStageEntry at $8952.
SetUpStageScrollTwice:
.a8
.i8
    lda ScrollXHiScreen
    sta <zBiosAl
    lda ScrollX
    sta <zBiosAh
    ZERO_BLOCK ScrollXFrac, $0030
    ZERO_BLOCK ScrollColumnBlocks, $0088
    stz OBJ_SPRITE_FLIP
    lda <zField8E
    pha
    CALL LoadStageEntry             ; the BSR to $8952: the stage's own entry records (the decompilation's label LoadStageEntryB is 050D's)
    pla
    sta <zField8E
    CALL MapOverlayBank7
    CALL StageSetUpScrollFor        ; the stage's own $A000 code's set-up
    ldy <zRasterEffect
    lda EffectSecondSetUp,y
    beq SetUpStageScrollTwice_at0
    ZERO_BLOCK ScrollXFrac, $0030
    ZERO_BLOCK ScrollColumnBlocks, $0088
    lda <zField8E
    pha
    CALL LoadStageEntry
    pla
    sta <zField8E
    CALL StageSetUpScrollByEffectFor
SetUpStageScrollTwice_at0:
    ZERO_BLOCK ScrollXFrac, $0030
    ZERO_BLOCK ScrollColumnBlocks, $0088
    JUMP LoadStageEntry
