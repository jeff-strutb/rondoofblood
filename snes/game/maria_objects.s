; Maria's objects: shared helpers: asm/rondo/object/maria_objects.s converted for the SA-1 (17 routines). Conventions: snes/game/player_input.s's head.
; A slot's word fields (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY) are native 16-bit words: slot 0's are read at NAME, the others by the slot
; doubled in X (SLOT2X / XKEEP, X and Y kept).

.p816
.include "state.inc"
.include "slot.inc"

.export MariaObjectStopX, MariaObjectStop, MariaObjectStopY, MariaObjectMarkOff
.export MariaClearObjectsBut, MariaObjectPlaceByState, MariaClaimKind3Slot, MariaObjectStartAnimation
.export MariaObjectHitByChecked, MariaObjectAbovePlayer, MariaObjectFrameFromPlayer, MariaObjectVelocityFromWork
.export MariaStartScriptSlot3, MariaObjectFarOffScreen, MariaObjectFrame24Next, MariaObjectFrameByPlayerFrame
.export MariaObjectFrame25

.segment "CODE"
.a8
.i8

; @disc load stage 0 1
; @disc bytes MariaSlotPlaces 6E:C6BD 20
; @disc bytes MariaSlotPlaceByState 6E:C6D1 18
; @disc bytes MariaFrameByPlayerFrame 6E:D3D1 8



; @original MariaObjectStopX 6E:C30D
; WHAT IT DOES: RichterObjectStopX at her address, the same bytes: stops an object along X.
; HOW: RichterObjectStopX's body.
; 16-bit: OBJ_VX as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X the object. Exit: all registers and flags kept.
MariaObjectStopX:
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
    rep #$20
.a16
    stz OBJ_VX,x
    sep #$20
.a8
    XKEEP
    rts

; @original MariaObjectStop 6E:C314
; WHAT IT DOES: Stops an object along X and Y.
; HOW: A BSR to MariaObjectStopX, then on into MariaObjectStopY.
; Entry: X the object. Exit: all registers and flags kept.
MariaObjectStop:
.a8
.i8
    jsr MariaObjectStopX

; @original MariaObjectStopY 6E:C316
; WHAT IT DOES: RichterObjectStopY at her address, the same bytes: stops an object along Y.
; HOW: RichterObjectStopY's body.
; 16-bit: OBJ_VY as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X the object. Exit: all registers and flags kept.
MariaObjectStopY:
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
    rep #$20
.a16
    stz OBJ_VY,x
    sep #$20
.a8
    XKEEP
    rts

; @original MariaObjectMarkOff 6E:C375
; WHAT IT DOES: Clears bit 4 of an object's sprite attribute (the bit MariaObjectMarkOn sets).
; HOW: The AND, then a branch to MariaObjectMarkOn's store.
; Entry: X the object. Exit: X and Y kept; A the new attribute, which its one caller (MariaKind15Swoop) does not read:
; its next step is MariaObjectAnimationTick, by X.
MariaObjectMarkOff:
.a8
.i8
    lda OBJ_SPRITE_ATTR,x
    and #$EF
    sta OBJ_SPRITE_ATTR,x  ; the tail of MariaObjectMarkOn the original branches into
    rts

; @original MariaClearObjectsBut 6E:C4BE
; WHAT IT DOES: Empties object slots 1 to 15, except an object of kind 4 and one of kind $0C in state 2 (item 4's);
; time back to normal and the pad's forced presses off.
; HOW: OBJ_KIND, and OBJ_STATE for kind $0C; ClearObject.
; Entry: nothing. Exit: X $10, Y kept. Its callers (the stage programs, through PlayerProgramClearObjects) read
; nothing it leaves: each goes on to a level start or object set-up that loads its own registers, or loads A.
MariaClearObjectsBut:
.a8
.i8
    ldx #$01
MariaClearObjectsBut_at2:
    lda OBJ_KIND,x
    cmp #$04
    beq MariaClearObjectsBut_at0
    cmp #$0C
    bne MariaClearObjectsBut_at1
    lda OBJ_STATE,x
    cmp #$02
    beq MariaClearObjectsBut_at0
MariaClearObjectsBut_at1:
    CALL VecClearObject
MariaClearObjectsBut_at0:
    inx
    cpx #$10
    bne MariaClearObjectsBut_at2
    stz TimeSlowMode
    stz PadForcedPress
    stz PadForcedPressB
    rts

; @original MariaObjectPlaceByState 6E:C6A5
; WHAT IT DOES: Puts a companion (slot 1 or 2) at its place beside her for the state she is in: the offsets from
; MariaSlotPlaces, the pair picked by MariaSlotPlaceByState and the slot.
; HOW: (slot - 1) * 2 plus the state's entry; the offsets to zTemp04 and zTemp06; the tail JMP to MariaObjectAtPlayer.
; Entry: X the object. Exit: X kept. Its one caller (MariaObjectKind4) loads A next and reads nothing else.
MariaObjectPlaceByState:
.a8
.i8
    txa
    dec a
    asl a
    ldy OBJ_STATE
    clc
    adc MariaSlotPlaceByState,y
    tay
    lda MariaSlotPlaces,y
    sta <zTemp04
    lda MariaSlotPlaces+1,y
    sta <zTemp06
    JUMP MariaObjectAtPlayer

; @original MariaClaimKind3Slot 6E:C706
; WHAT IT DOES: Makes sure a companion of kind 3 is out: slot 1 when it is empty; nothing when slot 1 holds kind 3;
; else slot 2 when it is empty.
; HOW: OBJ_KIND; ClearObject, kind 3. X is kept on the stack.
; Entry: X kept. Exit: X as it came (pulled back). Its callers (MariaItem7Part, MariaKind18) go on to a store and
; the tail JMP to ClearObject, which take X, and read nothing else. (claim_kind3_slot also gives the full register
; exit for Richter's copy in object/richter_objects.c, whose C still takes it.)
MariaClaimKind3Slot:
.a8
.i8
    phx
    ldx #$01
    lda OBJ_KIND,x
    bne MariaClaimKind3Slot_at0
    bra MariaClaimKind3Slot_at1
MariaClaimKind3Slot_at0:
    cmp #$03
    beq MariaClaimKind3Slot_at2
    inx
    lda OBJ_KIND,x
    bne MariaClaimKind3Slot_at2
MariaClaimKind3Slot_at1:
    CALL VecClearObject
    lda #$03
    sta OBJ_KIND,x
MariaClaimKind3Slot_at2:
    plx
    rts

; @original MariaObjectStartAnimation 6E:C7CF
; WHAT IT DOES: Starts an object's animation, sprite set 1, and moves it to its next state.
; HOW: MariaObjectSetAnimation, the store, the tail JMP to MariaObjectNextState.
; Entry: A the animation, X the object. Exit: X kept. Its callers read only X after it: those that JSR load A or
; read X next (MariaKind24's TXA); those that tail-JMP end a handler, after which MariaRunObjects reads X.
MariaObjectStartAnimation:
.a8
.i8
    CALL MariaObjectSetAnimation
    lda #$01
    sta OBJ_SPRITE_SET,x
    JUMP MariaObjectNextState

; @original MariaObjectHitByChecked 6E:CC0B
; WHAT IT DOES: Whether an object takes the hit its hit test found: the object that hit it (OBJ_HIT_BY_SLOT) must be
; slot 16 or more, hitting (OBJ_HITBOX_ON 2) and of health not below zero; then its hitbox goes off and its
; OBJ_WORK_D counts one down (C set). Otherwise its OBJ_WORK_P is cleared (C clear). OBJ_HIT_BY_SLOT is cleared
; either way.
; HOW: The hitter's slot in Y; its columns read by Y.
; Entry: X the object. Exit: C (the result) set when taken, clear when not; X kept. Its callers (MariaKind2Walk,
; MariaKind2Walk2, MariaKind2State5) branch on C and read nothing else: the next steps take X only.
MariaObjectHitByChecked:
.a8
.i8
    ldy OBJ_WORK_O,x
    cpy #$10
    bcc MariaObjectHitByChecked_at0
    lda OBJ_HITBOX_ON,y
    cmp #$02
    bne MariaObjectHitByChecked_at0
    lda OBJ_HEALTH,y
    bmi MariaObjectHitByChecked_at0
    stz OBJ_HITBOX_ON,x
    stz OBJ_WORK_O,x
    dec OBJ_WORK_D,x
    sec
    rts
MariaObjectHitByChecked_at0:
    stz OBJ_WORK_O,x
    stz OBJ_WORK_P,x
    clc
    rts

; @original MariaObjectAbovePlayer 6E:CE16
; WHAT IT DOES: Puts an object's Y ten rows above hers, and three more unless her frame is $42.
; HOW: OBJ_Y of slot 0 plus $FFF6, then plus $FFFD, as 16-bit adds (the slot doubled in X, X and Y kept).
; Entry: X the object. Exit: X and Y kept. Its callers (MariaItem4ExtraFollow, MariaItem4ExtraHeld) load A next.
MariaObjectAbovePlayer:
.a8
.i8
    SLOT2X
    rep #$20
.a16
    lda OBJ_Y
    clc
    adc #$FFF6
    sta OBJ_Y,x
    sep #$20
.a8
    XKEEP
    lda OBJ_FRAME
    cmp #$42
    bne MariaObjectAbovePlayer_at0
    rts
MariaObjectAbovePlayer_at0:
    SLOT2X
    rep #$20
.a16
    clc
    lda OBJ_Y,x
    adc #$FFFD
    sta OBJ_Y,x
    sep #$20
.a8
    XKEEP
    rts

; @original MariaObjectFrameFromPlayer 6E:CED0
; WHAT IT DOES: Gives an object the frame that goes with hers (her frame less $45, plus $11), shown on odd counts of
; zWaveCounter only (frame 0 on even ones).
; HOW: A subtract and an add; bit 0 of zWaveCounter.
; Entry: X the object. Exit: X and Y kept. Its callers read only X after it: MariaSequenceObjectTurn loads A next,
; and MariaSequenceObjectRise reaches it by a tail branch that ends the handler.
MariaObjectFrameFromPlayer:
.a8
.i8
    lda OBJ_FRAME
    sec
    sbc #$45
    clc
    adc #$11
    sta OBJ_FRAME,x
    lda <zWaveCounter
    and #$01
    beq MariaObjectFrameFromPlayer_at0
    rts
MariaObjectFrameFromPlayer_at0:
    stz OBJ_FRAME,x
    rts

; @original MariaObjectVelocityFromWork 6E:CFB5
; WHAT IT DOES: Points an object along the angle in its OBJ_WORK_D at the speed in OBJ_WORK_E (low) and OBJ_WORK_F
; (high).
; HOW: The speed to zTemp00-01, then SetVelocityFromAngle (through the kernel's vector at $4048).
; 16-bit: zTemp00 as native words (rep #$20, the slot doubled in Y or X where indexed); A, N and Z the original left from the high byte are rebuilt with XBA where read; no other flag or register is read after the runs.
; Entry: X the object. Exit: X kept. Its one caller (MariaItem3Rush) goes on to MariaObjectMove, which takes X only.
MariaObjectVelocityFromWork:
.a8
.i8
    lda OBJ_WORK_F,x
    xba
    lda OBJ_WORK_E,x
    rep #$20
.a16
    sta <zTemp00
    sep #$20
.a8
    lda OBJ_WORK_D,x
    CALL VecSetVelocityFromAngle
    rts

; @original MariaStartScriptSlot3 6E:D26B
; WHAT IT DOES: Starts a script in script slot 3 as kind 5, unless slot 3 is in use.
; HOW: StartSoleScriptSlot (through the kernel's vector at $4042) with X 3; X kept on the stack.
; Entry: A the script, X kept. Exit: X as it came (pulled back), Y the script (StartSoleScriptSlot leaves it there).
; Its callers load A next, and the two that call SoundCommand next (MariaKind15Fly, MariaKind15Swoop) give it that Y,
; which they know as the script they passed.
MariaStartScriptSlot3:
.a8
.i8
    phx
    ldx #$03
    CALL VecStartSoleScriptSlot
    plx
    rts

; @original MariaObjectFarOffScreen 6E:D33F
; WHAT IT DOES: Says whether an object is more than $30 pixels off the screen: 1 when it is, 0 when it is on the
; screen (X high byte 0) or near its edge.
; HOW: OBJ_X is loaded once as a word and its halves tested through XBA: OBJ_X_HI 0 is on the screen, $FF the screen to the left (off when X is below $D0), any other past the right
; (off from $30 on).
; 16-bit: OBJ_X as native words (rep #$20, the slot doubled in Y or X where indexed); A, N and Z the original left from the high byte are rebuilt with XBA where read; no other flag or register is read after the runs.
; Entry: X the object. Exit: A 1 (true) or 0, Z from it; X and Y kept. Its callers (MariaCrash1Come, MariaCrash1Cross,
; MariaCrash1Leave) branch on Z and read nothing else.
MariaObjectFarOffScreen:
.a8
.i8
    SLOT2X
    rep #$20
.a16
    lda OBJ_X,x
    sep #$20
.a8
    XKEEP
    xba
    beq MariaObjectFarOffScreen_at0
    inc a
    beq MariaObjectFarOffScreen_at1
    xba
    cmp #$30
    bcs MariaObjectFarOffScreen_at2
    bra MariaObjectFarOffScreen_at0
MariaObjectFarOffScreen_at1:
    xba
    cmp #$D0
    bcc MariaObjectFarOffScreen_at2
MariaObjectFarOffScreen_at0:
    lda #$00
    rts
MariaObjectFarOffScreen_at2:
    lda #$01
    rts

; @original MariaObjectFrame24Next 6E:D35D
; WHAT IT DOES: Gives an object frame $24, clears zFieldD2, and moves the object to its next state.
; HOW: The stores, the tail JMP to MariaObjectNextState.
; Entry: X the object. Exit: X and Y kept. Its one caller (MariaCrash1Come) reaches it by a tail branch that ends the
; handler, after which MariaRunObjects reads X only.
MariaObjectFrame24Next:
.a8
.i8
    lda #$24
    sta OBJ_FRAME,x
    stz <zFieldD2
    JUMP MariaObjectNextState

; @original MariaObjectFrameByPlayerFrame 6E:D38C
; WHAT IT DOES: Gives an object the frame MariaFrameByPlayerFrame pairs with hers (from frame $53).
; HOW: Her frame less $53 indexes the table.
; Entry: X the object. Exit: X kept. Its callers (MariaCrash1Cross, MariaCrash1Go) go on to
; MariaObjectMove or load A, and read nothing else.
MariaObjectFrameByPlayerFrame:
.a8
.i8
    lda OBJ_FRAME
    sec
    sbc #$53
    tay
    lda MariaFrameByPlayerFrame,y
    sta OBJ_FRAME,x
    rts

; @original MariaObjectFrame25 6E:D3BE
; WHAT IT DOES: Gives an object frame $25.
; HOW: One store.
; Entry: X the object. Exit: X and Y kept. Its one caller (MariaCrash1Go) loads A next.
MariaObjectFrame25:
.a8
.i8
    lda #$25
    sta OBJ_FRAME,x
    rts
