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

.export Native_DispatchByKind0259, Native_ByState025AAEFC, Native_JumpByStateTable025B545
.export Native_JumpByStateTable025C51C, Native_SoundWhenHurtThenByStateBADE, Native_JumpByPhaseTable025C40D
.export Native_JumpByPhaseTable025C068, Native_ScriptByWaveThenByStateBECE, Native_StageGateByState
.export Native_HitTestAllObjects
.import HitN, HitL, HitStale, Native_HitTestObject

; The jump through a table of the game's code addresses (the original's LDA table,Y / STA zTemp00 / LDA table+1,Y /
; STA zTemp01 / JMP (zTemp00)), Y the doubled index: zTemp00-01 the word the original stores, the jump an RTS to its
; translated entry. Exit at the jump: A the word's high byte, N and Z from it, Y and C as on entry, X kept, V kept.
.macro JUMP_BY_Y words, ents
    phx
    tyx
    rep #$20
    .a16
    lda f:words,x
    sta z:zTemp00
    lda f:ents,x
    plx
    pha
    sep #$20
    .a8
    lda z:zTemp01
    rts
.endmacro

; The state's handler: OBJ_STATE (or another field) doubled; C its bit 7.
.macro JUMP_BY_FIELD field, words, ents
    lda a:field,x
    asl a
    tay
    JUMP_BY_Y words, ents
.endmacro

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

; ByState025AAEFC (025A:6FC), JumpByStateTable025B545 (025B:545), JumpByStateTable025C51C (025C:51C),
; StageGateByState (0250:1BB): the object's state's handler (stage00_objects_a.c, enemies_l6_tables.c). X the object.
Native_ByState025AAEFC:
    JUMP_BY_FIELD OBJ_STATE, NW_ByState025AAEFC, NT_ByState025AAEFC
Native_JumpByStateTable025B545:
    JUMP_BY_FIELD OBJ_STATE, NW_ByState025B545, NT_ByState025B545
Native_JumpByStateTable025C51C:
    JUMP_BY_FIELD OBJ_STATE, NW_ByState025C51C, NT_ByState025C51C
Native_StageGateByState:
    JUMP_BY_FIELD OBJ_STATE, NW_ByState0250BB, NT_ByState0250BB

; JumpByPhaseTable025C40D (025C:40D: the table at AnimationLists+4), JumpByPhaseTable025C068 (025C:068): the
; object's step's handler (OBJ_SUBSTATE).
Native_JumpByPhaseTable025C40D:
    JUMP_BY_FIELD OBJ_SUBSTATE, NW_ByPhase025C40D, NT_ByPhase025C40D
Native_JumpByPhaseTable025C068:
    JUMP_BY_FIELD OBJ_SUBSTATE, NW_ByPhase025C068, NT_ByPhase025C068

; SoundWhenHurtThenByStateBADE (025C:2C9): SoundWhenHurtInStatesOneToThree, then the state's handler.
Native_SoundWhenHurtThenByStateBADE:
    jsr R_SoundWhenHurtInStatesOneToThree__6A6B7071
    JUMP_BY_FIELD OBJ_STATE, NW_ByState025CADE, NT_ByState025CADE

; ScriptByWaveThenByStateBECE (025C:6B9): StartScriptByWaveBit, then the state's handler.
Native_ScriptByWaveThenByStateBECE:
    jsr R_StartScriptByWaveBit__6A6B7071
    JUMP_BY_FIELD OBJ_STATE, NW_ByState025CECE, NT_ByState025CECE

; HitTestAllObjects (024F:3F8, hit_test.c): one frame of hit testing: the first sixteen hitboxes placed and the
; active ones listed (HitListBuild, again after a hit's handler), then each object from $57 down to $10 tested (one
; with no hitbox only has its hit taken cleared, all HitTestObject does for it); one whose hit timer runs has its
; hit taken cleared and the timer counted down.
; X kept (on the stack); C 0 at the end.
Native_HitTestAllObjects:
    phx
    jsr Native_ComputeHitboxPositions
    jsr HitListBuild
    ldx #$57
@obj:
    lda a:OBJ_HITBOX_ON,x
    bne :+
    stz a:OBJ_HIT_TAKEN,x       ; no hitbox: all HitTestObject does
    bra @timer
:   jsr Native_HitTestObject
    lda a:HitStale
    beq @timer
    jsr HitListBuild            ; a hit's handler ran: the boxes again, as the original reads them on
@timer:
    lda a:OBJ_INVULN_TIMER,x
    beq :+
    stz a:OBJ_HIT_TAKEN,x
    dec a:OBJ_INVULN_TIMER,x
:   dex
    cpx #$10
    bcs @obj
    plx
    rts

; HitListBuild: the slots $0F down to 0 whose box HitTestObject compares (OBJ_HITBOX_ON set, HitboxHi 0), in that
; order, to HitL; their count to HitN; HitStale cleared. X kept.
HitListBuild:
    phx
    ldx #$00
    ldy #$0F
@slot:
    lda a:OBJ_HITBOX_ON,y
    beq @no
    lda a:HitboxHi,y
    bne @no
    tya
    sta a:HitL,x
    inx
@no:
    dey
    bpl @slot
    stx a:HitN
    stz a:HitStale
    plx
    rts
