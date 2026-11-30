; stage.s -- set C (ANALYSIS-NATIVE.md: the stage frame, camera, scroll, layers, the stage's scripts), hand-ported to
; 65816 for the SA-1 from the decompilation (src/rondo/system/*.c first, asm/rondo/system/*.s for the bytes). Each
; routine is the original's step for step: the same game RAM written in the same order, the same exit registers where
; the callers read them; translated routines it calls by native.py's R_/E_ names, the game's code-address tables by
; NATIVE_TABLES (NW_ the words the game stores, NT_ their translated entries less one).

.p816
.smart -

.include "native.inc"
.include "ram.inc"

.export Native_RunScriptSlotByKind

.segment "GAME"
.a8
.i8

; RunScriptSlotByKind (0251:2CB, stage_script_slots.c): the step of script kind A (the table at $82DB by kind less
; one), X the slot. Exit at the jump: A the word's high byte, N and Z from it, Y the doubled index, C bit 7 of kind
; less one, X kept.
Native_RunScriptSlotByKind:
    dec a
    asl a
    tay
    phx
    tyx
    rep #$20
    .a16
    lda f:NW_ScriptKindSteps,x
    sta z:zTemp00
    lda f:NT_ScriptKindSteps,x
    plx
    pha
    sep #$20
    .a8
    lda z:zTemp01
    rts
