; Maria's item objects (kind 9): asm/rondo/object/maria_objects_items.s converted for the SA-1 (6 routines). Conventions: snes/game/player_input.s's head.
; A slot's word fields (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY) are two bytes a slot: slot 0's are read as the original's _LO and _HI bytes
; (NAME, NAME+1), the others by the slot doubled.

.p816
.include "state.inc"
.include "slot.inc"

.export MariaObjectSetFall, MariaItem7Part, MariaItem4Object, MariaObjectKind9
.export MariaObjectClearAfterSpeeds, MariaObjectFallStart7

.segment "CODE"
.a8
.i8

; @disc load stage 0 1
; @disc bytes MariaPieceSpeedsX 6E:CD96 8

; @original MariaObjectSetFall 6E:C31D
; WHAT IT DOES: RichterObjectSetFall at her address, the same bytes: an object's Y speed low byte A, its high byte
; plus the carry.
; HOW: RichterObjectSetFall's body, left byte-at-a-time: the caller hands over the low byte (A) and the carry (C) separately, so the
; high byte gets only the carry: no 16-bit operation exists to write. The doubled slot is made once (C kept by PHP/PLP).
; Entry: A the Y speed's new low byte, C the carry into its high byte, X the object. Exit: X kept; its one caller
; (MariaObjectKind9) reads nothing else.
MariaObjectSetFall:
.a8
.i8
    phx
    php
    pha
    txa
    asl a
    tax
    pla
    plp
    sta OBJ_VY,x
    lda #$00
    adc OBJ_VY+1,x
    sta OBJ_VY+1,x
    plx
    rts

; @original MariaItem7Part 6E:CC97
; WHAT IT DOES: The handler of kind 7, item 7's part: while the attack's object in its OBJ_WORK_D is out, sits 7 rows
; below it, as it faces and flips, sprite set 3 frame $13, an 8 by 8 hitbox 6 down, live, OBJ_WORK_N $0C. When the
; attack's object is gone it makes sure her kind-3 companion is out (MariaClaimKind3Slot) and is cleared. With
; PlayerKind7Caught set it is cleared at once, and zField93 (the item in hand) with it; PlayerKind7Caught is cleared.
; HOW: The attack's slot in Y; the copies: 16-bit, the index registers widened for the run (both slots doubled once, put back from the
; stack): X and Y are copied as words, 7 added to Y in one 16-bit add (A, N, Z differ from the original's high byte and nothing reads
; them: the next instruction loads A); MariaClaimKind3Slot; the tail JMPs to ClearObject. Also 16-bit: OBJ_X, OBJ_Y handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: zRichterObject the slot. Exit: X the slot (the result); MariaRunObjects reads nothing else.
MariaItem7Part:
.a8
.i8
    ldx <zRichterObject
    ldy OBJ_WORK_D,x
    lda OBJ_KIND,y
    bne @r73
    jmp MariaItem7Part_at0
@r73:
    lda #$03
    sta OBJ_SPRITE_SET,x
    lda #$13
    sta OBJ_FRAME,x
    rep #$30
.a16
.i16
    phx
    phy
    tya
    asl a
    tay
    txa
    asl a
    tax
    lda OBJ_X,y
    sta OBJ_X,x
    lda OBJ_Y,y
    clc
    adc #$0007
    sta OBJ_Y,x
    ply
    plx
    sep #$30
.a8
.i8
    lda OBJ_SPRITE_FLIP,y
    sta OBJ_SPRITE_FLIP,x
    lda OBJ_FACING_LEFT,y
    sta OBJ_FACING_LEFT,x
    lda #$06
    sta OBJ_HITBOX_DY,x
    lda #$08
    sta OBJ_HITBOX_HALF_H,x
    lda #$08
    sta OBJ_HITBOX_HALF_W,x
    lda #$01
    sta OBJ_HITBOX_ON,x
    lda #$0C
    sta OBJ_WORK_N,x
    lda PlayerKind7Caught
    bne MariaItem7Part_at1
    rts
MariaItem7Part_at0:
    lda PlayerKind7Caught
    bne MariaItem7Part_at1
    CALL MariaClaimKind3Slot
    stz PlayerKind7Caught
    JUMP VecClearObject
MariaItem7Part_at1:
    stz PlayerKind7Caught
    stz <zField93
    JUMP VecClearObject

; @original MariaItem4Object 6E:CD09
; WHAT IT DOES: The handler of kind 4, item 4's object: where she is, with a hitbox $10 high, 4 wide and $0E down,
; OBJ_WORK_N $0D; cleared once her Y's high byte is 1 (she is below the first screen).
; HOW: The tail JMPs to MariaObjectAtPlayerPlace and ClearObject.
; Entry: zRichterObject the slot. Exit: X the slot (the result); MariaRunObjects reads nothing else.
MariaItem4Object:
.a8
.i8
    ldx <zRichterObject
    lda OBJ_Y+1
    dec a
    beq MariaItem4Object_at0
    lda #$10
    sta OBJ_HITBOX_HALF_H,x
    lda #$04
    sta OBJ_HITBOX_HALF_W,x
    lda #$0E
    sta OBJ_HITBOX_DY,x
    lda #$0D
    sta OBJ_WORK_N,x
    JUMP MariaObjectAtPlayerPlace
MariaItem4Object_at0:
    JUMP VecClearObject

; @original MariaObjectKind9 6E:CD2B
; WHAT IT DOES: The handler of kind 9, four pieces in slots 5 to 8. State 0: the piece in slot 5 makes slots 6 to 8
; pieces too; each starts where she is, from her, facing right, with its X speed by slot (MariaPieceSpeedsX), the
; even slots also Y speed entry 0, its animation timer $20, frame $0D on by slot, sprite set 1, state 1. State 1:
; moves, falls by $38 a frame, and is cleared when its timer runs out.
; HOW: ClearObject for the new slots; MariaObjectFromPlayer, MariaObjectAtPlayerPlace, MariaSetVelocityYFromTable;
; MariaObjectMove. 16-bit: the X speed (the table's word, read by the slot doubled less 10, stored as one word) and the fall (one 16-bit add of
; $0038 to OBJ_VY, in place of the call of MariaObjectSetFall, which takes the low byte and the carry apart); A, N and Z differ and the
; next instructions load or set them; the tail JMPs to MariaObjectNextState and ClearObject. Also 16-bit: MariaPieceSpeedsX, OBJ_VX, OBJ_VY handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: zRichterObject the slot. Exit: X the slot (the result); MariaRunObjects reads nothing else.
MariaObjectKind9:
.a8
.i8
    ldx <zRichterObject
    lda OBJ_STATE,x
    bne MariaObjectKind9_at0
    cpx #$05
    bne MariaObjectKind9_at1
    phx
MariaObjectKind9_at2:
    inx
    CALL VecClearObject
    lda #$09
    sta OBJ_KIND,x
    cpx #$08
    bne MariaObjectKind9_at2
    plx
MariaObjectKind9_at1:
    CALL MariaObjectFromPlayer
    stz OBJ_FACING_LEFT,x
    CALL MariaObjectAtPlayerPlace
    txa
    asl a
    tay
    rep #$20
.a16
    lda MariaPieceSpeedsX-10,y
    sta OBJ_VX,y
    sep #$20
.a8
    txa
    and #$01
    bne MariaObjectKind9_at3
    lda #$00
    CALL MariaSetVelocityYFromTable
MariaObjectKind9_at3:
    lda #$20
    sta OBJ_HURT_TIMER,x
    txa
    sec
    sbc #$05
    clc
    adc #$0D
    sta OBJ_FRAME,x
    lda #$01
    sta OBJ_SPRITE_SET,x
    JUMP MariaObjectNextState
MariaObjectKind9_at0:
    CALL MariaObjectMove
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_VY,y
    clc
    adc #$0038
    sta OBJ_VY,y
    sep #$20
.a8
    dec OBJ_HURT_TIMER,x
    beq MariaObjectKind9_at4
    rts
MariaObjectKind9_at4:
    JUMP VecClearObject

; @original MariaObjectClearAfterSpeeds 6E:CD9E
; WHAT IT DOES: Empties the object's slot. Nothing is known to reach it: it sits after MariaPieceSpeedsX and no call,
; jump or table found goes to it.
; HOW: The tail JMP to ClearObject (the kernel's vector at $4054).
; Entry: X the object. Exit: X kept.
MariaObjectClearAfterSpeeds:
.a8
.i8
    JUMP VecClearObject

; @original MariaObjectFallStart7 6E:CDA1
; WHAT IT DOES: An object falls by $0038 a frame, with animation 7 and its next state.
; HOW: The stores, then the tail JMP to MariaObjectStartAnimation.
; Entry: X the object. Exit: X kept; its one caller (MariaItem4ExtraStart) reaches it by a tail JMP that ends the
; handler.
MariaObjectFallStart7:
.a8
.i8
    lda #$38
    sta OBJ_FALL_LO,x
    lda #$00
    sta OBJ_FALL_HI,x
    lda #$07
    JUMP MariaObjectStartAnimation
