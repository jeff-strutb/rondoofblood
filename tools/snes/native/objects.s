; objects.s -- set B (ANALYSIS-NATIVE.md: objects and enemies), hand-ported to 65816 for the SA-1 from the
; decompilation (src/rondo/object/*.c first, asm/rondo/object/*.s for the bytes): the object loop, the dispatch by
; kind, the hit tests and handling, the spawns. Each routine is the original's step for step: the same game RAM
; written in the same order, the same exit registers where the callers read them; the translated routines it calls
; by native.py's R_/E_ names, the game's code-address tables by native.py's NATIVE_TABLES (NW_ the PC Engine words
; the game stores, NT_ their translated entries less one).

.p816
.smart -

.include "native.inc"
.include "ram.inc"

.export Native_DispatchByKind0259

.segment "GAME"
.a8
.i8

; DispatchByKind0259 (0259:313, object_dispatch.c): the object in slot X to the code its kind names (stage 0's
; table at $AB3A, kind 1 first). zTemp00-01 get the handler's address as the original's jump reads it. Exit at the
; jump: A the table's high byte, N and Z from it, Y the table index (kind less 1, doubled), C bit 7 of kind less 1,
; X the slot, V as on entry. Kind 0: A 0, Z set. The jump is an RTS to the handler's entry less one (the stack as
; the original's JMP leaves it).
Native_DispatchByKind0259:
    lda a:OBJ_KIND,x
    beq @none
    dec a
    asl a                       ; C: bit 7 of kind less 1
    tay
    phx                         ; the slot, while X indexes the tables (long,X)
    tyx
    rep #$20
    .a16
    lda f:NW_KindHandlers0259,x
    sta z:zTemp00               ; zTemp00-01: the handler's address, as the original's JMP (zTemp00) reads it
    lda f:NT_KindHandlers0259,x
    plx
    pha                         ; its translated entry less one
    sep #$20
    .a8
    lda z:zTemp01               ; A the table's high byte, N and Z from it; C, V and Y untouched since
    rts
@none:
    rts
