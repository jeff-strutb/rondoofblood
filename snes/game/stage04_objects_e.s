; Stage 4's (the overlay of sectors 07DA-07E0) object handlers: asm/rondo/object/stage04_objects_e.s converted for the SA-1. Conventions: snes/game/CONVENTIONS.md.
; The overlay's tables are read from the disc as `@disc` tables local to this file (the image after the stage's load);
; handler words of dispatch tables are the routines' names, the frame lists the routines hand to StepObjectFrames in
; zTemp10-11 are the lists' own labels (a native address in this bank; StepObjectFrames reads them through the caller's
; data bank). The words of an object (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY) are reached as 16-bit words through the doubled slot in Y.

.p816
.include "state.inc"
.include "huc.inc"

.export SparkOnFirstScreen07DD, EmitAfterWait07DD, StepThenByState07DDC5EB
.export StepList07DDC610, ScrollShortOfRightEnd07DD, EnterBySideOrFloat07DD
.export PlaceRightWalkingLeft07DD, PlaceAbovePlayer07DD, BobOnCosine07DD
.export HitThenByState07DDC6E1, BreakChainOnHit07DD, LoadWithRider07DD
.export BySubstate07DDC770, StopAtPlaceOfRider07DD, BounceToRest07DD
.export StartState2_07DD, DriftAwayWhenFar07DD, BobSlowlyOnCosine07DD

.segment "CODE"
.a8
.i8

; @disc load stage 4
; @disc bytes SparkOnFirstScreen07DAList 71:C573 19
; @disc bytes EmitAfterWait07DAWaits 71:C5E7 4
; @disc code StepThenByState07DDC5EBStates 71:C600 2 map=4000:69,6000:6A,8000:6B pick=C633:EnterBySideOrFloat07DD,C6BC:BobOnCosine07DD
; @disc bytes StepList07DDC610List 71:C610 9
; @disc code HitThenByState07DDC6E1States 71:C6F6 6 map=4000:69,6000:6A,8000:6B pick=C746:LoadWithRider07DD,C829:AdvanceWhenRiderHit07DE,C859:RaiseSixSegments07DE,C8C9:HomingOnPlayer07DE,C92B:CountThenClear07DE,C770:BySubstate07DDC770
; @disc bytes BreakChainOnHit07DAPowers 71:C740 6
; @disc code BySubstate07DDC770Substates 71:C782 3 map=4000:69,6000:6A,8000:6B pick=C788:StopAtPlaceOfRider07DD,C7AD:BounceToRest07DD,C7EB:DriftAwayWhenFar07DD
; @disc bytes StopAtPlaceOfRider07DAPlaces 71:C7A9 4
; @disc bytes BounceToRest07DABounces 71:C7E3 8

; @original SparkOnFirstScreen07DD 71:C552
; WHAT IT DOES: Clears the object off the first screen or without an argument, and when the list at $C573 ends.
; HOW: StepObjectFrames. OBJ_X's high byte alone is tested (byte data). The list pointer zTemp10-11 is one 16-bit store.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
SparkOnFirstScreen07DD:
.a8
.i8
    txa
    asl a
    tay
    lda OBJ_X+1,y
    beq SparkOnFirstScreen07DD_at0
    JUMP VecClearObject
SparkOnFirstScreen07DD_at0:
    lda OBJ_START_ARG,x
    bne SparkOnFirstScreen07DD_at1
    JUMP VecClearObject
SparkOnFirstScreen07DD_at1:
    rep #$20
    .a16
    lda #.loword(SparkOnFirstScreen07DAList)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne SparkOnFirstScreen07DD_at2
    JUMP VecClearObject
SparkOnFirstScreen07DD_at2:
    rts

; @original EmitAfterWait07DD 71:C586
; WHAT IT DOES: State 0 loads the record with a wait of $40. When the 16-bit wait is out, starts a kind $31 object (number 0 in a
; free slot, others in an empty one of $43-$4D) and picks the next wait.
; HOW: A 16-bit countdown.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
EmitAfterWait07DD:
.a8
.i8
    lda OBJ_STATE,x
    bne EmitAfterWait07DD_at0
    CALL VecLoadObjectRecord
    lda #$40
    sta OBJ_PIECE_PLACE,x
    rts
EmitAfterWait07DD_at0:
    lda OBJ_PIECE_PLACE,x
    ora OBJ_PIECE_NEXT,x
    beq EmitAfterWait07DD_at1
    lda OBJ_PIECE_PLACE,x
    sec
    sbc #$01
    sta OBJ_PIECE_PLACE,x
    lda OBJ_PIECE_NEXT,x
    sbc #$00
    sta OBJ_PIECE_NEXT,x
    rts
EmitAfterWait07DD_at1:
    lda OBJ_START_ARG,x
    beq EmitAfterWait07DD_at3
    ldy #$43
EmitAfterWait07DD_at2:
    lda OBJ_KIND,y
    beq EmitAfterWait07DD_at4
    iny
    cpy #$4E
    bcc EmitAfterWait07DD_at2
    rts
EmitAfterWait07DD_at3:
    CALL VecFindFreeSlotFrom30
    bcc EmitAfterWait07DD_at5
EmitAfterWait07DD_at4:
    CALL VecClearObjectInY
    lda #$31
    CALL VecStartObjectAtPlace
    lda OBJ_START_ARG,x
    sta OBJ_START_ARG,y
    lda OBJ_START_ARG,x
    and #$03
    asl a
    tay
    lda EmitAfterWait07DAWaits,y
    sta OBJ_PIECE_PLACE,x
    lda EmitAfterWait07DAWaits+1,y
    sta OBJ_PIECE_NEXT,x
EmitAfterWait07DD_at5:
    rts

; @original StepThenByState07DDC5EB 71:C5EB
; WHAT IT DOES: Steps the list at $C610 ($C604) and goes to the state's handler.
; HOW: A table of handlers at $C600. The handler address is one 16-bit store into zTemp00; A (the high byte, N, Z) is reproduced with XBA.
; Entry: X the object. Exit: as the handler leaves them.
StepThenByState07DDC5EB:
.a8
.i8
    jsr StepList07DDC610
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda StepThenByState07DDC5EBStates,y
    sta <zTemp00
    sep #$20
    .a8
    xba
    jmp (zTemp00)

; @original StepList07DDC610 71:C604
; WHAT IT DOES: Steps the list at $C610.
; HOW: A tail jump to StepObjectFrames. The list pointer zTemp10-11 is one 16-bit store.
; Entry: X the object. Exit: as StepObjectFrames (a tail jump); StepThenByState07DDC5EB reads no register after it.
StepList07DDC610:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(StepList07DDC610List)
    sta <zTemp10
    sep #$20
    .a8
    JUMP VecStepObjectFrames

; @original ScrollShortOfRightEnd07DD 71:C619
; WHAT IT DOES: As ScrollShortOfRightEnd051B: carry set when the camera is two screens or more short of the right end, or one
; short with its low byte under $E0.
; HOW: The same instructions at this address.
; Entry: none. Exit: C the answer, A the difference or ScrollXLo.
ScrollShortOfRightEnd07DD:
.a8
.i8
    lda ScrollXMaxHi
    sec
    sbc ScrollXHiScreen
    cmp #$02
    bcs ScrollShortOfRightEnd07DD_at0
    cmp #$00
    beq ScrollShortOfRightEnd07DD_at1
    lda ScrollX
    cmp #$E0
    bcs ScrollShortOfRightEnd07DD_at1
    sec
ScrollShortOfRightEnd07DD_at0:
    rts
ScrollShortOfRightEnd07DD_at1:
    clc
    rts

; @original EnterBySideOrFloat07DD 71:C633
; WHAT IT DOES: With an argument: placed off the right ($C696), then hidden at a random height ($48-$96) with loop flags $20.
; Without: placed at the right or the left of the screen by the player's side, as EnterFromEdgeBySide051B.
; HOW: LoadObjectRecord, two NextRandom, ScrollShortOfRightEnd07DD. OBJ_X and OBJ_VX are 16-bit stores; OBJ_Y (high byte 0, low byte the random sum) is one 16-bit store of the masked sum.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
EnterBySideOrFloat07DD:
.a8
.i8
    CALL VecLoadObjectRecord
    lda OBJ_START_ARG,x
    beq EnterBySideOrFloat07DD_at0
    jsr PlaceRightWalkingLeft07DD
    stz OBJ_HITBOX_ON,x
    lda #$80
    sta OBJ_SPRITE_FLIP,x
    CALL VecNextRandom
    and #$3F
    clc
    adc #$48
    sta <zTemp00
    CALL VecNextRandom
    and #$0F
    clc
    adc <zTemp00
    pha
    txa
    asl a
    tay
    pla
    rep #$20
    .a16
    and #$00FF
    sta OBJ_Y,y
    sep #$20
    .a8
    lda #$20
    sta OBJ_LOOP_FLAGS,x
    stz OBJ_HIT_REACTION,x
    rts
EnterBySideOrFloat07DD_at0:
    lda OBJ_X
    cmp #$40
    bcc PlaceRightWalkingLeft07DD
    cmp #$C0
    bcs EnterBySideOrFloat07DD_at1
    jsr ScrollShortOfRightEnd07DD
    bcc EnterBySideOrFloat07DD_at1
    lda OBJ_FACING_LEFT
    beq PlaceRightWalkingLeft07DD
EnterBySideOrFloat07DD_at1:
    lda #$01
    sta OBJ_FACING_LEFT,x
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$FFF0
    sta OBJ_X,y
    lda #$0140
    sta OBJ_VX,y
    sep #$20
    .a8
    bra PlaceAbovePlayer07DD

; @original PlaceRightWalkingLeft07DD 71:C696
; WHAT IT DOES: At X $0110 with X speed $FEC0, then Y from the player's ($C6AA).
; HOW: Stores. OBJ_X and OBJ_VX are 16-bit stores.
; Entry: X the object. Exit: X kept; its callers read no register after it. It runs on into PlaceAbovePlayer07DD.
PlaceRightWalkingLeft07DD:
.a8
.i8
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$0110
    sta OBJ_X,y
    lda #$FEC0
    sta OBJ_VX,y
    sep #$20
    .a8

; @original PlaceAbovePlayer07DD 71:C6AA
; WHAT IT DOES: Y the player's less $10.
; HOW: A 16-bit subtraction. One 16-bit subtraction of the player's OBJ_Y.
; Entry: X the object. Exit: X kept; its callers read no register after it.
PlaceAbovePlayer07DD:
.a8
.i8
    txa
    asl a
    tay
    rep #$20
    .a16
    sec
    lda OBJ_Y
    sbc #$0010
    sta OBJ_Y,y
    sep #$20
    .a8
    rts

; @original BobOnCosine07DD 71:C6BC
; WHAT IT DOES: As BobOnCosine051B: Y speed from the cosine of OBJ_WORK_D, magnitude 1.0; moves, and advances the angle by 2.
; HOW: ScaleByCosine and ApplyVelocity. The speed in zTemp00-01 is a 16-bit store; OBJ_VY is a 16-bit copy of the product's two bytes (SpriteFlipMask, zPlaneRowsLeft).
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
BobOnCosine07DD:
.a8
.i8
    rep #$20
    .a16
    lda #$0100
    sta <zTemp00
    sep #$20
    .a8
    lda OBJ_PIECE_NEXT,x
    CALL VecScaleByCosine
    txa
    asl a
    tay
    rep #$20
    .a16
    lda <SpriteFlipMask
    sta OBJ_VY,y
    sep #$20
    .a8
    CALL VecApplyVelocity
    lda OBJ_PIECE_NEXT,x
    clc
    adc #$02
    sta OBJ_PIECE_NEXT,x
    rts

; @original HitThenByState07DDC6E1 71:C6E1
; WHAT IT DOES: Breaks the chain on a hit ($C702) and goes to the state's handler.
; HOW: A table of handlers at $C6F6. The handler address is one 16-bit store into zTemp00; A (the high byte, N, Z) is reproduced with XBA.
; Entry: X the object. Exit: as the handler leaves them.
HitThenByState07DDC6E1:
.a8
.i8
    jsr BreakChainOnHit07DD
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda HitThenByState07DDC6E1States,y
    sta <zTemp00
    sep #$20
    .a8
    xba
    jmp (zTemp00)

; @original BreakChainOnHit07DD 71:C702
; WHAT IT DOES: A hit outside state 4: the next slot becomes kind $9C, the six after it lose their hit boxes and pace bits and
; take attack powers from the table; this one goes to state 4 without a hit box or picture.
; HOW: A loop over slots X+2 to X+7.
; Entry: X the object. Exit: X kept (pushed and pulled); HitThenByState07DDC6E1 reads no register after it.
BreakChainOnHit07DD:
.a8
.i8
    lda OBJ_HIT_STATUS,x
    and #$80
    beq BreakChainOnHit07DD_at1
    lda OBJ_STATE,x
    cmp #$04
    beq BreakChainOnHit07DD_at1
    phx
    inx
    lda #$9C
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    inx
    ldy #$00
BreakChainOnHit07DD_at0:
    lda BreakChainOnHit07DAPowers,y
    sta OBJ_ATTACK_POWER,x
    stz OBJ_HITBOX_ON,x
    lda OBJ_PACE,x
    and #$87
    sta OBJ_PACE,x
    inx
    iny
    cpy #$06
    bcc BreakChainOnHit07DD_at0
    plx
    stz OBJ_HITBOX_ON,x
    stz OBJ_FRAME,x
    lda #$04
    sta OBJ_STATE,x
BreakChainOnHit07DD_at1:
    rts

; @original LoadWithRider07DD 71:C746
; WHAT IT DOES: Loads the record with a wait of $60 and starts a kind $34 object in the next slot; argument bit 7 goes to state 5,
; and $FF to substate 2.
; HOW: ClearObjectInY and StartObjectAtPlace.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
LoadWithRider07DD:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$60
    sta OBJ_PIECE_PLACE,x
    txa
    tay
    iny
    CALL VecClearObjectInY
    lda #$34
    CALL VecStartObjectAtPlace
    lda OBJ_START_ARG,x
    bpl LoadWithRider07DD_at0
    lda #$05
    sta OBJ_STATE,x
    lda OBJ_START_ARG,x
    cmp #$FF
    bne LoadWithRider07DD_at0
    lda #$02
    sta OBJ_SUBSTATE,x
LoadWithRider07DD_at0:
    rts

; @original BySubstate07DDC770 71:C770
; WHAT IT DOES: Goes to the substate's handler.
; HOW: A table of handlers at $C782. The handler address is one 16-bit store into zTemp00; A (the high byte, N, Z) is reproduced with XBA.
; Entry: X the object. Exit: as the handler leaves them.
BySubstate07DDC770:
.a8
.i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
    .a16
    lda BySubstate07DDC770Substates,y
    sta <zTemp00
    sep #$20
    .a8
    xba
    jmp (zTemp00)

; @original StopAtPlaceOfRider07DD 71:C788
; WHAT IT DOES: On the first screen, once left of the X the table gives for slot Y's argument, slows to $0020 and goes on.
; HOW: Y is the caller's; the argument's low seven bits index the table. OBJ_X's high byte and low byte are tested as bytes; OBJ_VX is a 16-bit store; the table byte is held on the stack so Y can be the doubled slot.
; Entry: X the object, Y as the dispatch left it (the slot whose OBJ_START_ARG it reads, as the bytes index it). Exit:
; X kept; no caller reads more (it ends an object's handler).
StopAtPlaceOfRider07DD:
.a8
.i8
    lda OBJ_START_ARG,y
    and #$7F
    tay
    lda StopAtPlaceOfRider07DAPlaces,y
    pha
    txa
    asl a
    tay
    lda OBJ_X+1,y
    beq StopAtPlaceOfRider07DD_lo
    pla
    rts
StopAtPlaceOfRider07DD_lo:
    lda OBJ_X,y
    cmp 1,s
    pla
    bcs StopAtPlaceOfRider07DD_at0
    rep #$20
    .a16
    lda #$0020
    sta OBJ_VX,y
    sep #$20
    .a8
    inc OBJ_SUBSTATE,x
StopAtPlaceOfRider07DD_at0:
    rts

; @original BounceToRest07DD 71:C7AD
; WHAT IT DOES: Falls; landing at Y $B8 on the first screen, bounces up to three times by the table, then goes to state 2.
; HOW: ApplyGravity and ApplyVelocity; OBJ_WORK_J counts the bounces. OBJ_Y's high byte is tested and its low byte compared and stored as bytes (byte data); OBJ_VY is a 16-bit load from the bounce table.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
BounceToRest07DD:
.a8
.i8
    CALL VecApplyGravity
    CALL VecApplyVelocity
    txa
    asl a
    tay
    lda OBJ_Y+1,y
    bne StartState2_07DD_at0
    lda OBJ_Y,y
    cmp #$B8
    bcc StartState2_07DD_at0
    lda #$B8
    sta OBJ_Y,y
    lda OBJ_WORK_J,x
    cmp #$03
    bcs StartState2_07DD
    asl a
    phx
    tax
    rep #$20
    .a16
    lda BounceToRest07DABounces,x
    sta OBJ_VY,y
    sep #$20
    .a8
    plx
    inc OBJ_WORK_J,x
    rts

; @original StartState2_07DD 71:C7DD
; WHAT IT DOES: Goes to state 2.
; HOW: A store.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
StartState2_07DD:
.a8
.i8
    lda #$02
    sta OBJ_STATE,x
StartState2_07DD_at0:
    rts

; @original DriftAwayWhenFar07DD 71:C7EB
; WHAT IT DOES: Within $30 of the player, state 2; else drifts left at $FFC0 and bobs ($C7FF).
; HOW: DistanceXToPlayer, ApplyVelocityX. OBJ_VX is a 16-bit store.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler). It runs on into
; BobSlowlyOnCosine07DD.
DriftAwayWhenFar07DD:
.a8
.i8
    CALL VecDistanceXToPlayer
    cmp #$30
    bcc StartState2_07DD
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$FFC0
    sta OBJ_VX,y
    sep #$20
    .a8
    CALL VecApplyVelocityX

; @original BobSlowlyOnCosine07DD 71:C7FF
; WHAT IT DOES: Y speed from the cosine of OBJ_WORK_D at $20, moves down it and advances the angle by 2; each turn resets Y to $CE.
; HOW: ScaleByCosine and ApplyVelocityY. The speed in zTemp00-01 is a 16-bit store; OBJ_VY a 16-bit copy of the product; OBJ_Y's low byte alone is stored.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
BobSlowlyOnCosine07DD:
.a8
.i8
    rep #$20
    .a16
    lda #$0020
    sta <zTemp00
    sep #$20
    .a8
    lda OBJ_PIECE_NEXT,x
    CALL VecScaleByCosine
    txa
    asl a
    tay
    rep #$20
    .a16
    lda <SpriteFlipMask
    sta OBJ_VY,y
    sep #$20
    .a8
    CALL VecApplyVelocityY
    lda OBJ_PIECE_NEXT,x
    clc
    adc #$02
    sta OBJ_PIECE_NEXT,x
    bcc BobSlowlyOnCosine07DD_at0
    txa
    asl a
    tay
    lda #$CE
    sta OBJ_Y,y
BobSlowlyOnCosine07DD_at0:
    rts
