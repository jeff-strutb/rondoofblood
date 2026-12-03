; Maria's items 3, 6 and 8: asm/rondo/object/maria_objects_items2.s converted for the SA-1 (9 routines). Conventions: snes/game/player_input.s's head.
; The HuC6280 instructions the 65816 lacks come from snes/game/huc.inc.
; A slot's word fields (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY) are two bytes a slot: slot 0's are read as the original's _LO and _HI bytes
; (NAME, NAME+1), the others by the slot doubled (Y := 2 * X, made once where a routine needs it).

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"

.export MariaItem3, MariaItem3Start, MariaItem3Fly, MariaItem3Rush
.export MariaItem6, MariaItem6Piece, MariaItem6PieceHitbox, MariaItem6PieceFly
.export MariaItem8

.segment "CODE"
.a8
.i8

; @disc load stage 0 1
; @disc bytes MariaKind2WallAhead 6E:CA6D 2
; @disc code MariaItem3States 6E:CF41 3
; @disc bytes MariaItem3Angles 6E:CF8D 2
; @disc bytes MariaItem3Turns 6E:CFC6 4
; @disc bytes MariaPieceFacings 6E:D16A 6
; @disc bytes MariaPieceVyLo 6E:D170 6
; @disc bytes MariaPieceVyHi 6E:D176 6
; @disc bytes MariaPieceVx 6E:D17C 6
; @disc bytes MariaItem8Adds 6E:D24B 8
; @disc bytes MariaItem8Timers 6E:D253 8
; @disc bytes MariaItem8Angles 6E:D25B 8
; @disc bytes MariaItem8Animations 6E:D263 8

; @original MariaItem3 6E:CF3B
; WHAT IT DOES: The handler of item 3's object (kind 3): its state's routine from MariaItem3States (start, fly,
; rush).
; HOW: MariaStateDoubled, then the JMP (table,X).
; Entry: zRichterObject the slot. Exit: X (the result) as the state's routine leaves it, the slot; MariaRunObjects
; reads nothing else.
MariaItem3:
.a8
.i8
    CALL MariaStateDoubled
    jmp (MariaItem3States,x)

; @original MariaItem3Start 6E:CF47
; WHAT IT DOES: State 0 of item 3's object: from her (facing and flip), $10 back and $10 up from her, a hitbox $20
; by $40 at 5 across and 4 down, live, OBJ_WORK_N $0C; its angle by facing (MariaItem3Angles), speed $0200; then
; animation 8 and its next state.
; HOW: MariaObjectFromPlayer, MariaObjectAtPlayer; the tail JMP to MariaObjectStartAnimation.
; Entry: zRichterObject the slot. Exit: X the slot (the result).
MariaItem3Start:
.a8
.i8
    ldx <zRichterObject
    CALL MariaObjectFromPlayer
    lda #$F0
    sta <zTemp04
    lda #$F0
    sta <zTemp06
    CALL MariaObjectAtPlayer
    lda #$04
    sta OBJ_HITBOX_DY,x
    lda #$05
    sta OBJ_HITBOX_DX,x
    lda #$20
    sta OBJ_HITBOX_HALF_H,x
    lda #$10
    sta OBJ_HITBOX_HALF_W,x
    lda #$01
    sta OBJ_HITBOX_ON,x
    lda #$0C
    sta OBJ_WORK_N,x
    ldy OBJ_FACING_LEFT,x
    lda MariaItem3Angles,y
    sta OBJ_FLY_ANGLE,x
    lda #$00
    sta OBJ_FLY_SPEED_LO,x
    lda #$02
    sta OBJ_FLY_SPEED_HI,x
    lda #$08
    JUMP MariaObjectStartAnimation

; @original MariaItem3Fly 6E:CF8F
; WHAT IT DOES: State 1 of item 3's object: it moves; while its animation runs its angle turns by MariaItem3Turns the
; way it faces and its velocity follows (on into MariaObjectVelocityFromWork); when the animation has stopped,
; OBJ_WORK_N $0D, the next animation and its next state.
; HOW: MariaObjectMove, MariaObjectAnimationRunning's Z; MariaObjectSetAnimation, the tail JMP to MariaObjectNextState.
; Entry: zRichterObject the slot. Exit: X the slot (the result).
MariaItem3Fly:
.a8
.i8
    ldx <zRichterObject
    CALL MariaObjectMove
    CALL MariaObjectAnimationRunning
    bne MariaItem3Fly_at0
    lda #$0D
    sta OBJ_WORK_N,x
    lda OBJ_WORK_A,x
    inc a
    CALL MariaObjectSetAnimation
    JUMP MariaObjectNextState
MariaItem3Fly_at0:
    ldy OBJ_FACING_LEFT,x
    lda OBJ_FLY_ANGLE,x
    clc
    adc MariaItem3Turns,y
    sta OBJ_FLY_ANGLE,x
    JUMP MariaObjectVelocityFromWork  ; the original runs on into it

; @original MariaItem3Rush 6E:CFCA
; WHAT IT DOES: State 2 of item 3's object: it animates, its speed grows by $0030 a frame, every eighth frame its angle
; turns by the second pair of MariaItem3Turns; its velocity follows and it moves; on a screen past the first with its
; X from $30 to $CF it is cleared.
; HOW: MariaObjectAnimationTick, the 16-bit add, zWaveCounter, a BSR to MariaObjectVelocityFromWork, MariaObjectMove;
; the tail JMP to ClearObject. 16-bit: none; OBJ_FLY_SPEED_LO and _HI are two separate byte arrays 88 bytes apart (not a word of WORDS.txt), so the add of $0030 stays byte by byte. OBJ_X's high and low bytes are tested on their own (byte data), by the slot doubled in Y made once.
; Entry: zRichterObject the slot. Exit: X the slot (the result).
MariaItem3Rush:
.a8
.i8
    ldx <zRichterObject
    CALL MariaObjectAnimationTick
    lda OBJ_FLY_SPEED_LO,x
    clc
    adc #$30
    sta OBJ_FLY_SPEED_LO,x
    lda #$00
    adc OBJ_FLY_SPEED_HI,x
    sta OBJ_FLY_SPEED_HI,x
    lda <zWaveCounter
    and #$07
    bne MariaItem3Rush_at0
    ldy OBJ_FACING_LEFT,x
    lda OBJ_FLY_ANGLE,x
    clc
    adc MariaItem3Turns+2,y
    sta OBJ_FLY_ANGLE,x
MariaItem3Rush_at0:
    CALL MariaObjectVelocityFromWork
    CALL MariaObjectMove
    txa
    asl a
    tay
    lda OBJ_X+1,y
    bne @r148
    jmp MariaVelocityFromWorkRts
@r148:
    lda OBJ_X,y
    cmp #$30
    bcs @r151
    jmp MariaVelocityFromWorkRts
@r151:
    cmp #$D0
    bcc @r153
    jmp MariaVelocityFromWorkRts
@r153:
    JUMP VecClearObject

; @original MariaItem6 6E:D00A
; WHAT IT DOES: The handler of item 6's object (kind 6), by state. 0: from her, 2 across and 2 up, a hitbox $10 by $0A,
; live; X speed entry 9 the way it faces, Y speed entry 7, a fall of $0024, OBJ_WORK_N $0C, sprite set 1, frame $2D,
; its next state. 1: it moves and falls; below the screen it is cleared; on the way down 8 rows above solid ground it
; lands (its Y up by the row, stopped, Y speed entry $0E on bit 4, animation $0B); with something of bit 1 ahead it
; stops along X. 2: it moves; when its animation has stopped, slots after it up to $0A are emptied and become pieces of
; kind 20 at slot 5's place and flip, and it shows frame $30 for $20 frames. 3: it moves until that timer runs out,
; then is cleared.
; HOW: DEC of the state in A for each; the calls named; the tail JMPs to MariaObjectNextState, MariaKind2Clear,
; MariaObjectStartAnimation and ClearObject. 16-bit: the pieces' copy of slot 5's X and Y (two 16-bit copies by the slot doubled in Y); OBJ_Y, its high byte and OBJ_VY's high byte are used as bytes (compared with constants, the subtraction does not carry into the high byte). A and flags of the copies are dead (the next instruction loads A). Also 16-bit: OBJ_X, OBJ_Y handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: zRichterObject the slot. Exit: X the slot (the result); MariaRunObjects reads nothing else.
MariaItem6:
.a8
.i8
    ldx <zRichterObject
    lda OBJ_STATE,x
    bne MariaItem6_at0
    CALL MariaObjectFromPlayer
    lda #$02
    sta <zTemp04
    lda #$FE
    sta <zTemp06
    CALL MariaObjectAtPlayer
    lda #$08
    sta OBJ_HITBOX_HALF_H,x
    lda #$05
    sta OBJ_HITBOX_HALF_W,x
    lda #$01
    sta OBJ_HITBOX_ON,x
    lda #$09
    CALL MariaSetVelocityXFromTable
    CALL MariaObjectFacingVelocity
    lda #$07
    CALL MariaSetVelocityYFromTable
    lda #$24
    sta OBJ_FALL_LO,x
    lda #$00
    sta OBJ_FALL_HI,x
    lda #$0C
    sta OBJ_WORK_N,x
    lda #$01
    sta OBJ_SPRITE_SET,x
    lda #$2D
    sta OBJ_FRAME,x
    JUMP MariaObjectNextState
MariaItem6_at0:
    dec a
    beq @r201
    jmp MariaItem6_at1
@r201:
    CALL MariaObjectMove
    CALL MariaObjectFallCapped
    txa
    asl a
    tay
    lda OBJ_Y+1,y
    cmp #$01
    bne MariaItem6_at2
    JUMP MariaKind2Clear
MariaItem6_at2:
    cmp #$FF
    beq MariaItem6_at3
    lda OBJ_VY+1,y
    bmi MariaItem6_at3
    lda #$08
    CALL MariaObjectProbeBelowAny
    beq MariaItem6_at3
    lda #$00
    CALL MariaObjectProbeBelow
    beq MariaItem6_at4
MariaItem6_at3:
    ldy OBJ_FACING_LEFT,x
    lda MariaKind2WallAhead,y
    CLY_KEEP
    CALL MariaObjectProbeAtBit1
    beq MariaItem6_at5
    CALL MariaObjectStopX
MariaItem6_at5:
    rts
MariaItem6_at4:
    lda #$08
    CALL MariaObjectProbeBelowAny
    pha
    txa
    asl a
    tay
    lda OBJ_Y,y
    sec
    sbc <zTemp02
    sta OBJ_Y,y
    CALL MariaObjectStop
    stz OBJ_Y_FRAC,x
    pla
    and #$10
    beq MariaItem6_at6
    lda #$0E
    CALL MariaSetVelocityYFromTable
MariaItem6_at6:
    lda #$0B
    JUMP MariaObjectStartAnimation
MariaItem6_at1:
    dec a
    beq @r248
    jmp MariaItem6_at7
@r248:
    CALL MariaObjectMove
    CALL MariaObjectAnimationRunning
    beq MariaItem6_at8
    rts
MariaItem6_at8:
    phx
MariaItem6_at9:
    inx
    CALL VecClearObject
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_X+10
    sta OBJ_X,y
    lda OBJ_Y+10
    sta OBJ_Y,y
    sep #$20
.a8
    lda #$14
    sta OBJ_KIND,x
    lda OBJ_SPRITE_FLIP+5
    sta OBJ_SPRITE_FLIP,x
    cpx #$0B
    bne MariaItem6_at9
    plx
    lda #$30
    sta OBJ_FRAME,x
    lda #$20
    sta OBJ_HURT_TIMER,x
    JUMP MariaObjectNextState
MariaItem6_at7:
    CALL MariaObjectMove
    dec OBJ_HURT_TIMER,x
    beq MariaItem6_at10
    rts
MariaItem6_at10:
    JUMP VecClearObject

; @original MariaItem6Piece 6E:D107
; WHAT IT DOES: The handler of kind 20, one of item 6's pieces (slots 6 to 11). State 0: its facing, Y speed and X
; speed entry by its slot (MariaPieceFacings, MariaPieceVyLo and Hi, MariaPieceVx), a fall of $FFD0 (rising), then
; its hitbox (MariaItem6PieceHitbox). Later states: MariaItem6PieceFly.
; HOW: The slot less 6 indexes the tables; MariaSetVelocityXFromTable, MariaObjectFacingVelocity; on into
; MariaItem6PieceHitbox; the branch to MariaItem6PieceFly. 16-bit: OBJ_VY is built from the two byte tables MariaPieceVyHi (xba) and MariaPieceVyLo and stored as one word (the table index is pushed meanwhile); A, N, Z differ and the next instruction loads A.
; Entry: zRichterObject the slot. Exit: X the slot (the result); MariaRunObjects reads nothing else.
MariaItem6Piece:
.a8
.i8
    ldx <zRichterObject
    lda OBJ_STATE,x
    bne MariaItem6PieceFly
    txa
    sec
    sbc #$06
    tay
    lda MariaPieceFacings,y
    sta OBJ_FACING_LEFT,x
    lda #$D0
    sta OBJ_FALL_LO,x
    lda #$FF
    sta OBJ_FALL_HI,x
    lda MariaPieceVyHi,y
    xba
    lda MariaPieceVyLo,y
    phy
    rep #$20
.a16
    pha
    txa
    asl a
    tay
    pla
    sta OBJ_VY,y
    sep #$20
.a8
    ply
    lda MariaPieceVx,y
    CALL MariaSetVelocityXFromTable
    CALL MariaObjectFacingVelocity

; @original MariaItem6PieceHitbox 6E:D138
; WHAT IT DOES: An item piece's hitbox: $08 high, $0C wide, 4 to the left, live; OBJ_WORK_N 5; animation 0 and its
; next state.
; HOW: The stores, then the tail JMP to MariaObjectStartAnimation.
; Entry: X the object. Exit: X kept; its callers read only X after it (each reaches it by a tail JMP or on into it,
; ending a handler).
MariaItem6PieceHitbox:
.a8
.i8
    lda #$04
    sta OBJ_HITBOX_HALF_H,x
    lda #$06
    sta OBJ_HITBOX_HALF_W,x
    lda #$FC
    sta OBJ_HITBOX_DX,x
    lda #$01
    sta OBJ_HITBOX_ON,x
    lda #$05
    sta OBJ_WORK_N,x
    lda #$00
    JUMP MariaObjectStartAnimation

; @original MariaItem6PieceFly 6E:D156
; WHAT IT DOES: An item 6 piece after its start: it animates, moves and falls, and is cleared above the screen.
; HOW: MariaObjectAnimationTick, MariaObjectMove, MariaObjectFallCapped; the tail JMP to ClearObject. OBJ_Y's high byte alone (byte data), by the slot doubled in Y.
; Entry: X the object. Exit: X kept.
MariaItem6PieceFly:
.a8
.i8
    CALL MariaObjectAnimationTick
    CALL MariaObjectMove
    CALL MariaObjectFallCapped
    txa
    asl a
    tay
    lda OBJ_Y+1,y
    cmp #$FF
    beq MariaItem6PieceFly_at0
    rts
MariaItem6PieceFly_at0:
    JUMP VecClearObject

; @original MariaItem8 6E:D182
; WHAT IT DOES: The handler of item 8's objects (kind 8, slots 5 to 12). State 0: the one in slot 5 makes slots 6 to
; 12 kind 8 as well and plays sound $0A; each starts from her (2 across, 2 up), a hitbox $10 by $0A, live, OBJ_WORK_N
; 6, X speed entry $0F, facing right, with its own angle, delay and animation by slot (MariaItem8Angles,
; MariaItem8Timers, MariaItem8Animations). Later: while its delay runs it shows no frame and moves against the scroll;
; then it falls along the cosine of its angle (speed $0080), the angle turning by 4 a frame, and moves. Struck by an
; object whose hitbox is 2 with OBJ_WORK_P 1 or 2, it ends next frame (timer 1, no hitbox); when its animation has
; stopped, the item's first use is due again and it is cleared.
; HOW: The slot less 5 indexes the tables; SoundCommand; ScaleByCosine and zProduct1-2; OBJ_HIT_BY_SLOT;
; MariaObjectAnimationRunning; the tail JMPs to MariaObjectStartAnimation, MariaObjectAgainstScroll and ClearObject.
; The add of MariaItem8Adds to $80 at $D1F8 is made and its result left unused, as the assembly does. 16-bit: zTemp00-01 gets $0080 as one word store (the add into A that follows is kept for its flags); OBJ_VY is stored from zProduct1-2 as one 16-bit copy (A, N, Z differ and the next instructions load A). Also 16-bit: zTemp00, zProduct1, OBJ_VY handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: zRichterObject the slot. Exit: X the slot (the result); MariaRunObjects reads nothing else.
MariaItem8:
.a8
.i8
    ldx <zRichterObject
    lda OBJ_STATE,x
    bne MariaItem8_at0
    cpx #$05
    bne MariaItem8_at1
    lda #$08
    CLY_KEEP
MariaItem8_at2:
    sta OBJ_KIND+6,y
    iny
    cpy #$07
    bne MariaItem8_at2
    lda #$0A
    CALL VecSoundCommand
MariaItem8_at1:
    CALL MariaObjectFromPlayer
    lda #$02
    sta <zTemp04
    lda #$FE
    sta <zTemp06
    CALL MariaObjectAtPlayer
    lda #$08
    sta OBJ_HITBOX_HALF_H,x
    lda #$05
    sta OBJ_HITBOX_HALF_W,x
    lda #$01
    sta OBJ_HITBOX_ON,x
    lda #$06
    sta OBJ_WORK_N,x
    lda #$0F
    CALL MariaSetVelocityXFromTable
    CALL MariaObjectFacingVelocity
    txa
    sec
    sbc #$05
    tay
    lda MariaItem8Angles,y
    sta OBJ_FLY_ANGLE,x
    lda MariaItem8Timers,y
    sta OBJ_ANIM_TIMER,x
    stz OBJ_FACING_LEFT,x
    lda MariaItem8Animations,y
    JUMP MariaObjectStartAnimation
MariaItem8_at0:
    lda OBJ_ANIM_TIMER,x
    beq MariaItem8_at3
    stz OBJ_FRAME,x
    dec OBJ_ANIM_TIMER,x
    JUMP MariaObjectAgainstScroll
MariaItem8_at3:
    txa
    sec
    sbc #$05
    tay
    rep #$20
.a16
    lda #$0080
    sta <zTemp00
    sep #$20
.a8
    lda #$80
    clc
    adc MariaItem8Adds,y
    lda OBJ_FLY_ANGLE,x
    CALL VecScaleByCosine
    lda OBJ_FLY_ANGLE,x
    clc
    adc #$04
    sta OBJ_FLY_ANGLE,x
    txa
    asl a
    tay
    rep #$20
.a16
    lda <zProduct1
    sta OBJ_VY,y
    sep #$20
.a8
    CALL MariaObjectMove
    ldy OBJ_HIT_BY_SLOT,x
    lda OBJ_HITBOX_ON,y
    cmp #$02
    bne MariaItem8_at4
    lda OBJ_WORK_P,x
    cmp #$01
    beq MariaItem8_at5
    cmp #$02
    beq MariaItem8_at5
MariaItem8_at4:
    CALL MariaObjectAnimationRunning
    bne MariaItem8_at6
    lda #$01
    sta PlayerItemFirstUse
    JUMP VecClearObject
MariaItem8_at6:
    rts
MariaItem8_at5:
    lda #$01
    sta OBJ_HURT_TIMER,x
    stz OBJ_WORK_P,x
    stz OBJ_HITBOX_ON,x
    rts

; the two instructions the original branches to in another file (MariaObjectVelocityFromWork+16 there)
MariaVelocityFromWorkRts:
    rts
