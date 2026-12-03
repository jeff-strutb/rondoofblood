; asm/rondo/system/stage_init.s converted for the SA-1: InitStage of the overlay Stage 0 runs, of the overlay at sector
; 10BE (InitStageB) and of the one at 12CE (InitStageC, SetUpStageScrollTwice12CE). Conventions:
; snes/game/player_input.s's head; snes/game/huc.inc; snes/game/CONVENTIONS.md.
;
; Each routine ends by running on into the overlay's LoadStageEntry (the code that follows it in the original): a tail
; jump to it here.

.p816
.include "state.inc"

.export InitStage, InitStageB, InitStageC, SetUpStageScrollTwice12CE

.segment "CODE"
.a8
.i8

; The HuC6280's two TAIs of zeros that clear the scroll state (ScrollXFrac for $30 bytes and ScrollColumnBlocks for $88), as runs of
; the port's bytes for the same original bytes; A, X, Y and the flags are kept, as the TAI keeps them.
.macro CLEAR_SCROLL_STATE
    php
    phx
    CLEAR_ORIG_3E00_48                      ; the original's $3E00-$3E2F
    CLEAR_ORIG_3E66_136                     ; and $3E66-$3EED, whatever the port's names (state.map) put there
    plx
    plp
.endmacro

; @original InitStage 6B:88EC
; WHAT IT DOES: Starts a stage: clears the screen and the scroll state, loads the section's entry
; record, maps the object bank and runs the overlay's set-up at $A94C; when the section's
; effect byte has a second set-up, clears and loads again and runs the one at $A9B1; then
; clears the scroll state once more and runs on into the entry loader.
; Twenty-one stage overlays hold this code.
; HOW: ClearScreenState with the scroll kept in zBiosAl, the scroll state cleared (CLEAR_SCROLL_STATE), LoadStageEntry
; through the overlay's copy, MapOverlayBank7, and the overlay's own code.
; Entry: X and Y as the clears push them. Exit: as LoadStageEntry; X and V as the set-up code left them.
InitStage:
.a8
.i8
    lda ScrollXHiScreen
    sta <zBiosAl
    lda ScrollX
    sta <zBiosAh
    CALL VecClearScreenState
    bra InitStage_at0
    lda ScrollXHiScreen
    sta <zBiosAl
    lda ScrollX
    sta <zBiosAh
InitStage_at0:
    CLEAR_SCROLL_STATE
    stz OBJ_SPRITE_FLIP
    lda <zField8E
    pha
    CALL LoadStageEntry
    pla
    sta <zField8E
    CALL MapOverlayBank7
    CALL StageSetUpScrollFor        ; the JSR at $8922: the stage's own $A000 code's set-up (stage_tables.s)
    ldy <zRasterEffect
    lda EffectSecondSetUp,y
    bne :+
    jmp InitStage_at1
:   CLEAR_SCROLL_STATE
    lda <zField8E
    pha
    CALL LoadStageEntry
    pla
    sta <zField8E
    CALL StageSetUpScrollByEffectFor ; the JSR at $8942
InitStage_at1:
    CLEAR_SCROLL_STATE
    JUMP LoadStageEntry

; @original InitStageB 6B:88EC
; WHAT IT DOES: Starts a stage: clears the screen and the scroll state, loads the section's entry
; record, maps the object bank and runs the overlay's set-up at $ACDC; when the section's
; effect byte has a second set-up, clears and loads again and runs the one at $AD41; then
; clears the scroll state once more and runs on into the entry loader.
; The same code as InitStage; this overlay's set-ups are at different addresses (StageSetUpScroll10C5 and
; StageSetUpScrollByEffect10C5, named for the same addresses in the listing).
; HOW: As InitStage; the original's branch to ScriptPlaceTitleObjectB ($8944) is to the final clear of the scroll state.
; Entry: X and Y as the clears push them. Exit: as LoadStageEntryR; X and V as the set-up code left them.
InitStageB:
.a8
.i8
    lda ScrollXHiScreen
    sta <zBiosAl
    lda ScrollX
    sta <zBiosAh
    CALL VecClearScreenState
    bra InitStageB_at0
    lda ScrollXHiScreen
    sta <zBiosAl
    lda ScrollX
    sta <zBiosAh
InitStageB_at0:
    CLEAR_SCROLL_STATE
    stz OBJ_SPRITE_FLIP
    lda <zField8E
    pha
    CALL LoadStageEntry             ; the original's BSR to $8952: the loaded program's own entry loader (four programs run this code)
    pla
    sta <zField8E
    CALL MapOverlayBank7
    CALL StageSetUpScroll10C5
    ldy <zRasterEffect
    lda EffectSecondSetUpB,y
    bne :+
    jmp InitStageB_at1
:   CLEAR_SCROLL_STATE
    lda <zField8E
    pha
    CALL LoadStageEntry
    pla
    sta <zField8E
    CALL StageSetUpScrollByEffect10C5
InitStageB_at1:
    CLEAR_SCROLL_STATE
    JUMP LoadStageEntry

; @original InitStageC 6B:88EC
; WHAT IT DOES: Starts a stage: clears the screen and the scroll state, loads the section's entry
; record, maps the object bank and runs the overlay's set-up at $ACD5; when the section's
; effect byte has a second set-up, clears and loads again and runs the one at $AD3A; then
; clears the scroll state once more and runs on into the entry loader.
; The same code as InitStage; this overlay's set-ups are at different addresses (StageSetUpScroll12D5 and
; StageSetUpScrollByEffect12D5, named for the same addresses in the listing).
; HOW: ClearScreenState with the scroll kept in zBiosAl, then on into SetUpStageScrollTwice12CE past its own copy of the
; first four instructions (the original's branch to SetUpStageScrollTwice12CE+10).
; Entry: X and Y as the clears push them. Exit: as LoadStageEntryT; X and V as the set-up code left them.
InitStageC:
.a8
.i8
    lda ScrollXHiScreen
    sta <zBiosAl
    lda ScrollX
    sta <zBiosAh
    CALL VecClearScreenState
    bra SetUpStageScrollTwice12CE_at0

; @original SetUpStageScrollTwice12CE 6B:88FB
; WHAT IT DOES: InitStageC without the screen clear: keeps the camera's X in zBiosAl-Ah, then clears the scroll
; state, loads the section's entry and runs the overlay's set-ups, as InitStageC does from $8905.
; HOW: Two loads and stores, then runs into the code InitStageC also branches to.
; Entry: X and Y as the clears push them. Exit: as LoadStageEntryT; X and V as the set-up code left them.
SetUpStageScrollTwice12CE:
.a8
.i8
    lda ScrollXHiScreen
    sta <zBiosAl
    lda ScrollX
    sta <zBiosAh
SetUpStageScrollTwice12CE_at0:
    CLEAR_SCROLL_STATE
    stz OBJ_SPRITE_FLIP
    lda <zField8E
    pha
    CALL LoadStageEntry             ; the original's BSR to $8952: the loaded program's own entry loader
    pla
    sta <zField8E
    CALL MapOverlayBank7
    CALL StageSetUpScroll12D5
    ldy <zRasterEffect
    lda EffectSecondSetUpC,y
    bne :+
    jmp SetUpStageScrollTwice12CE_at1
:   CLEAR_SCROLL_STATE
    lda <zField8E
    pha
    CALL LoadStageEntry
    pla
    sta <zField8E
    CALL StageSetUpScrollByEffect12D5
SetUpStageScrollTwice12CE_at1:
    CLEAR_SCROLL_STATE
    JUMP LoadStageEntry

; Each overlay's table of effects with a second set-up, from the disc (the overlays at 10BE and 12CE are the ones stages 27
; and 12 load).
; @disc load stage 0
; @disc bytes EffectSecondSetUp 6B:88CE 30
; @disc load stage 27
; @disc bytes EffectSecondSetUpB 6B:88CE 30
; @disc load stage 12
; @disc bytes EffectSecondSetUpC 6B:88CE 30
