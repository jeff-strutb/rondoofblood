; Maria's companions: asm/rondo/object/maria_objects_slots.s converted for the SA-1 (7 routines). Conventions: snes/game/player_input.s's head.
; A slot's word fields (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY) are two bytes a slot: 16-bit accesses by the slot doubled in an index
; register, single bytes (the original's _LO or _HI array alone) with the same index.

.p816
.include "state.inc"
.include "slot.inc"

.export MariaObjectAtPlayerPlace, MariaObjectKind1, MariaObjectKind3, MariaObjectKind4
.export MariaRunCompanions, MariaRunCompanionKind, MariaObjectAnimationWait

.segment "CODE"
.a8
.i8

; @disc load stage 0 1
; @disc bytes MariaCompanionYOffsets 6E:C63D 4
; @disc bytes MariaCompanionXOffsets 6E:C641 4
; @disc code MariaCompanionHandlers 6E:C6F7 6

; @original MariaObjectAtPlayerPlace 6E:C52F
; WHAT IT DOES: RichterObjectAtPlayerPlace at her address, the same bytes: puts an object where she is.
; HOW: Her X and Y words are copied to zTemp00-03 and to the slot as 16-bit copies; Y kept (SLOT2/YKEEP).
; Entry: X the object. Exit: X and Y kept. Its callers read only X after it.
MariaObjectAtPlayerPlace:
.a8
.i8
    SLOT2
    rep #$20
    .a16
    lda OBJ_X
    sta <zTemp00
    sta OBJ_X,y
    lda OBJ_Y
    sta <zTemp02
    sta OBJ_Y,y
    sep #$20
    .a8
    YKEEP
    rts

; @original MariaObjectKind1 6E:C58D
; WHAT IT DOES: The handler of her companions of kinds 1 and 2. State 0: after OBJ_ANIM_TIMER runs out, animation 3,
; sprite set 3, state 1, a place beside her by slot and the frame tick (OBJ_WORK_E, MariaCompanionYOffsets and
; MariaCompanionXOffsets), and a terrain read $10 rows below her: on ground (bit 3) the timer is set to $10. State 1:
; while its timer runs, rises from its place one row a frame more (OBJ_WORK_D counts the rows) as its animation runs;
; it ends when its animation ends with her hit timer below 8, her invincibility on or the game in sub-mode 3; at the
; end of its own timer it starts script 8 and is cleared.
; HOW: The stage overlay's read at $8006; MariaObjectAnimationWait, which ends this handler while the animation runs. The place beside her is her Y word plus the table's byte (and #$00FF) as one 16-bit add, her X's low byte alone plus its table byte (byte data); the terrain point is X's low byte as a word and her Y plus $10 as one 16-bit add (C identical for the bcs); the rising row is the low byte alone (byte data).
; Entry: zRichterObject the slot. Exit: X the slot (the result); its caller reads nothing else.
MariaObjectKind1:
.a8
.i8
    ldx <zRichterObject
    lda OBJ_STATE,x
    beq @r72
    jmp MariaObjectKind1_at0
@r72:
    lda OBJ_ANIM_TIMER,x
    beq MariaObjectKind1_at1
    dec OBJ_ANIM_TIMER,x
    beq @r76
    jmp MariaObjectKind1_at2
@r76:
MariaObjectKind1_at1:
    lda #$03
    CALL MariaObjectSetAnimation
    lda #$03
    sta OBJ_SPRITE_SET,x
    inc OBJ_STATE,x
    txa
    dec a
    sta <zTemp00
    lda <zFrameTick
    and #$02
    ora <zTemp00
    sta OBJ_WORK_E,x
    tay
    phx
    txa
    asl a
    tax
    lda MariaCompanionYOffsets,y
    rep #$20
    .a16
    and #$00FF
    clc
    adc OBJ_Y
    sta OBJ_Y,x
    sep #$20
    .a8
    lda OBJ_X
    clc
    adc MariaCompanionXOffsets,y
    sta OBJ_X,x
    plx
    rep #$20
    .a16
    lda OBJ_X
    and #$00FF
    sta <zTemp00
    clc
    lda OBJ_Y
    adc #$0010
    sta <zTemp02
    sep #$20
    .a8
    bcs MariaObjectKind1_at2
    CALL StageTerrainRead
    and #$08
    beq MariaObjectKind1_at2
    lda #$10
    sta OBJ_ANIM_TIMER,x
MariaObjectKind1_at2:
    rts
MariaObjectKind1_at0:
    lda OBJ_ANIM_TIMER,x
    beq MariaObjectKind1_at3
    dec OBJ_ANIM_TIMER,x
    bne MariaObjectKind1_at3
    phx
    lda #$08
    CALL MariaStartHitScript
    plx
MariaObjectKind1_at4:
    JUMP VecClearObject
MariaObjectKind1_at3:
    ldy OBJ_WORK_E,x
    lda OBJ_WORK_D,x
    eor #$FF
    inc a
    clc
    adc MariaCompanionYOffsets,y
    clc
    adc OBJ_Y
    xba
    txa
    asl a
    tay
    xba
    sta OBJ_Y,y
    inc OBJ_WORK_D,x
    jsr MariaObjectAnimationWait
    lda OBJ_ANIM_TIMER
    cmp #$08
    bcc MariaObjectKind1_at4
    lda PlayerInvincibleTimer
    bne MariaObjectKind1_at4
    lda <zGameSubMode
    cmp #$03
    beq MariaObjectKind1_at4
    stz OBJ_WORK_D,x
    stz OBJ_STATE,x
    rts

; @original MariaObjectKind3 6E:C645
; WHAT IT DOES: The handler of her companion of kind 3: cleared when she is hit (her state 9). State 0: where she
; is, OBJ_SPRITE_FLIP from hers, sprite set 1, frame $2B, timer $80, state 1. State 1: stays where she is, marked,
; until its timer runs out, then is cleared.
; HOW: MariaObjectTake2FE8, MariaObjectAtPlayerPlace, MariaObjectMarkOn; the tail JMPs to MariaObjectNextState and
; MariaObjectClear.
; Entry: zRichterObject the slot. Exit: X the slot (the result); its caller reads nothing else.
MariaObjectKind3:
.a8
.i8
    ldx <zRichterObject
    lda OBJ_STATE
    cmp #$09
    bne @sk134
    JUMP MariaObjectClear
@sk134:
    lda OBJ_STATE,x
    bne MariaObjectKind3_at0
    CALL MariaObjectTake2FE8
    jsr MariaObjectAtPlayerPlace
    lda #$01
    sta OBJ_SPRITE_SET,x
    lda #$2B
    sta OBJ_FRAME,x
    lda #$80
    sta OBJ_ANIM_TIMER,x
    JUMP MariaObjectNextState
MariaObjectKind3_at0:
    jsr MariaObjectAtPlayerPlace
    CALL MariaObjectMarkOn
    dec OBJ_ANIM_TIMER,x
    bne @sk150
    JUMP MariaObjectClear
@sk150:
    rts

; @original MariaObjectKind4 6E:C67A
; WHAT IT DOES: The handler of her companions of kinds 4 and 5: cleared when she is hit (her state 9). State 0:
; from her (MariaObjectFromPlayer), marked, at its place beside her, sprite set 3, animation $13, state 1. State 1:
; moves, and stays at its place while its animation runs; cleared when it ends.
; HOW: MariaObjectPlaceByState (a BSR, then run on into at the end); MariaObjectMove, MariaObjectAnimationRunning.
; Entry: zRichterObject the slot. Exit: X the slot (the result); its caller reads nothing else.
MariaObjectKind4:
.a8
.i8
    ldx <zRichterObject
    lda OBJ_STATE
    cmp #$09
    bne @sk165
    JUMP MariaObjectClear
@sk165:
    lda OBJ_STATE,x
    bne MariaObjectKind4_at0
    CALL MariaObjectFromPlayer
    CALL MariaObjectMarkOn
    CALL MariaObjectPlaceByState
    lda #$03
    sta OBJ_SPRITE_SET,x
    lda #$13
    CALL MariaObjectSetAnimation
    JUMP MariaObjectNextState
MariaObjectKind4_at0:
    CALL MariaObjectMove
    CALL MariaObjectAnimationRunning
    bne @sk179
    JUMP MariaObjectClear
@sk179:
    JUMP MariaObjectPlaceByState  ; the original runs on into it

; @original MariaRunCompanions 6E:C6E3
; WHAT IT DOES: Runs her companions in slots 1 and 2.
; HOW: zRichterObject the slot, a BSR to MariaRunCompanionKind; X as the handler left it, one up, until 3.
; Entry: nothing. Exit: X 3; its one caller (MariaRunObjects) loads X next and reads nothing else.
MariaRunCompanions:
.a8
.i8
    ldx #$01
MariaRunCompanions_at0:
    stx <zRichterObject
    jsr MariaRunCompanionKind
    inx
    cpx #$03
    bne MariaRunCompanions_at0
    rts

; @original MariaRunCompanionKind 6E:C6EF
; WHAT IT DOES: Runs a companion's handler by its kind (MariaCompanionHandlers: none, kinds 1 and 2, kind 3, kinds 4
; and 5).
; HOW: OBJ_KIND doubled; the JMP (table,X). A word past the four handlers goes to the routine at it.
; Entry: X the slot. Exit: X (the result) as the handler leaves it.
MariaRunCompanionKind:
.a8
.i8
    lda OBJ_KIND,x
    asl a
    tax
    jmp (MariaCompanionHandlers,x)

; @original MariaObjectAnimationWait 6E:DD84
; WHAT IT DOES: Steps an object's animation and, unless the tick left Z set (the animation stopped or a frame of 0),
; returns to its caller's caller: the caller's own work waits for the animation.
; HOW: MariaObjectAnimationTick; on Z clear the caller's return address is pulled (PLA PLA).
; Entry: X the object. Exit: X kept. Returns true when it dropped the caller's return address (the tick left Z
; clear): the caller then ends at once, and its caller (a run of the objects) reads X only. Its one caller
; (MariaObjectKind1) loads A after a false.
MariaObjectAnimationWait:
.a8
.i8
    CALL MariaObjectAnimationTick
    beq MariaObjectAnimationWait_at0
    pla
    pla
MariaObjectAnimationWait_at0:
    rts
