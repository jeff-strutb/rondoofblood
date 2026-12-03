; Stage 2's object handlers, the first part: asm/rondo/object/stage02_objects_a.s (the overlay of sectors 051B and 051C,
; its routines from $B195 to $B9BD) converted for the SA-1. Conventions: snes/game/CONVENTIONS.md.
;
; The overlay's tables are read from the disc as `@disc` tables local to this file (the image after stage 2's load); the
; handler words of the dispatch tables are the routines' names (the build writes them), the frame lists the routines hand
; to StepObjectFrames in zTemp10-11 are the lists' own labels here (a native address in this bank; StepObjectFrames
; reads them through the caller's data bank). An object's place and speed are words (rep #$20 runs, the slot doubled in X or Y).

.p816
.include "state.inc"
.include "slot.inc"

.export BounceSpeeds051B, StepListThenFallOrLeave051B, CountCheckThenByState051B, TurnListThenState2_051B
.export SetHitBoxByFrame051B, SetHitBoxStretched051B, SetHitBoxCrouched051B, LandThenBySubstate051B
.export ThrowOnAnimation051B, BySubstate051B678, BreakWhenCameraReaches051B, HitThenByState051B730
.export StepListB819, LandWithSpeedsB7CF, StepThenCountOutOrLand051B, CountBoxHitByState051B871
.export SetHitBoxByFrame051B894, State3WhenHit051B, LoadThenPartTwoSlotsOn051B, SwayThenState2_051B
.export BySubstate051B963, NextAttackFromList051B, SubstateThreeIfNear051B, AnimateThenDropThree051B

.segment "CODE"
.a8
.i8

; @disc load stage 2
; @disc bytes BounceSpeeds051BTable 70:B1C3 32
; @disc bytes List_B21E 70:B21E 7
; @disc code CountCheckThenByState051BStates 70:B2FF 7 pick=B324:LoadThenStateByKindByte,B678:BySubstate051B678,B5B5:JumpByPhaseTable051B5B5
; @disc ptrs TurnListThenState2_051BLists 70:B498 2
; @disc bytes List_B49C 70:B49C 17
; @disc bytes List_B4AD 70:B4AD 3
; @disc code LandThenBySubstate051BSubstates 70:B50E 3 pick=B52F:ThrowOnAnimation051B
; @disc bytes List_B57A 70:B57A 35
; @disc bytes ThrowOnAnimation051BKinds 70:B59D 8
; @disc bytes ThrowOnAnimation051BSpeeds 70:B5A5 16
; @disc code BySubstate051B678Substates 70:B68A 3 pick=B690:DrawTileScriptByHighBits,B6A1:BreakWhenCameraReaches051B
; @disc code HitThenByState051B730States 70:B760 5 pick=B76A:LoadRecordB04,B76E:FollowBlockWhileState5
; @disc bytes List_B819 70:B819 33
; @disc bytes LandWithSpeedsB7CFSpeeds 70:B83A 20
; @disc bytes List_B86C 70:B86C 5
; @disc code CountBoxHitByState051B871States 70:B88C 4 pick=B8FE:LoadThenPartTwoSlotsOn051B
; @disc bytes List_B950 70:B950 17
; @disc bytes SwayThenState2_051BSpeeds 70:B961 2
; @disc code BySubstate051B963Substates 70:B975 5 pick=B9A5:SubstateThreeIfNear051B,B9BD:AnimateThenDropThree051B
; @disc bytes NextAttackFromList051BOrder 70:B99D 8
; @disc bytes List_BA06 70:BA06 35

; zTemp10-11 the animation list (a native address)
.macro SETLIST list
    rep #$20
    .a16
    lda #.loword(list)
    sta <zTemp10
    sep #$20
    .a8
.endmacro

; @original BounceSpeeds051B 70:B195
; WHAT IT DOES: In state 0 loads the record, sets sprite set 4 and picks one of eight speed pairs at random; else goes
; on at $B203.
; HOW: A table row of four bytes by NextRandom's low three bits; 16-bit: OBJ_VX and OBJ_VY are word copies from the row (the slot doubled in X, X pushed and pulled).
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
BounceSpeeds051B:
    .a8
    .i8
    lda OBJ_STATE,x
    bne StepListThenFallOrLeave051B
    CALL VecLoadObjectRecord
    lda #$04
    sta OBJ_SPRITE_SET,x
    CALL VecNextRandom
    and #$07
    asl a
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda BounceSpeeds051BTable,y
    sta OBJ_VX,x                ; the speed pair: two word copies from the row
    lda BounceSpeeds051BTable+2,y
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    rts

; @original StepListThenFallOrLeave051B 70:B203
; WHAT IT DOES: Steps the list at $B21E; on the first screen below its top (Y high 0 or negative) falls under gravity,
; else the slot is cleared.
; HOW: StepObjectFrames, then ApplyGravityUnlimited and ApplyVelocity, or ClearObject. No 16-bit quantity: the position's high byte is tested alone (byte access, the slot doubled in Y).
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
StepListThenFallOrLeave051B:
    .a8
    .i8
    SETLIST List_B21E
    CALL VecStepObjectFrames
    txa
    asl a
    tay
    lda OBJ_Y+1,y               ; the position's high byte alone: 0 or negative (byte data)
    beq StepListThenFallOrLeave051B_at0
    bmi StepListThenFallOrLeave051B_at0
    JUMP VecClearObject
StepListThenFallOrLeave051B_at0:
    CALL VecApplyGravityUnlimited
    JUMP VecApplyVelocity

; @original CountCheckThenByState051B 70:B2E7
; WHAT IT DOES: Counts OBJ_WORK_F up, runs the hit check at $B30D and goes to the state's handler.
; HOW: A table of handlers (CountCheckThenByState051BStates) by the state doubled, the handler's address in
; zTemp00-01, jumped through. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Entry: X the object. Exit: as the handler leaves them.
CountCheckThenByState051B:
    .a8
    .i8
    inc OBJ_SWOOP_SPEED_LO,x
    CALL StateSixOnStatusBit7
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda CountCheckThenByState051BStates,y
    sta <zTemp00
    sep #$20
    .a8
    lda <zTemp01                ; A the high byte, N and Z from it, as the original
    jmp (zTemp00)

; @original TurnListThenState2_051B 70:B475
; WHAT IT DOES: Runs $B4B0 for the hit box, steps the list picked by the swoop speed and facing, and when it ends sets
; the box and state 2.
; HOW: A table of list addresses (TurnListThenState2_051BLists) by OBJ_SWOOP_SPEED_HI xor OBJ_FACING_LEFT. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
TurnListThenState2_051B:
    .a8
    .i8
    jsr SetHitBoxByFrame051B
    lda OBJ_SWOOP_SPEED_HI,x
    eor OBJ_FACING_LEFT,x
    asl a
    tay
    rep #$20
    .a16
    lda TurnListThenState2_051BLists,y
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne TurnListThenState2_051B_at0
    CALL SetHitBox0C18
    lda #$02
    sta OBJ_STATE,x
TurnListThenState2_051B_at0:
    rts

; @original SetHitBoxByFrame051B 70:B4B0
; WHAT IT DOES: Sets the hit box by the frame: $0A and $0B stretched ($B4CD), $0D crouched ($B4E2), else the standing
; box ($B4BF).
; HOW: Compares, then goes to the arm; the standing box is SetHitBox0C18 (another file), which the original runs on into.
; Entry: X the object. Exit: X kept; TurnListThenState2_051B reads no register after it.
SetHitBoxByFrame051B:
    .a8
    .i8
    lda OBJ_FRAME,x
    cmp #$0A
    beq SetHitBoxStretched051B
    cmp #$0B
    beq SetHitBoxStretched051B
    cmp #$0D
    beq SetHitBoxCrouched051B
    JUMP SetHitBox0C18

; @original SetHitBoxStretched051B 70:B4CD
; WHAT IT DOES: The stretched hit box: offset -8, 4; half size $14 by $14.
; HOW: Four stores.
; Entry: X the object. Exit: X kept; its callers read no register after it.
SetHitBoxStretched051B:
    .a8
    .i8
    lda #$F8
    sta OBJ_HITBOX_DX,x
    lda #$04
    sta OBJ_HITBOX_DY,x
    lda #$14
    sta OBJ_HITBOX_HALF_W,x
    lda #$14
    sta OBJ_HITBOX_HALF_H,x
    rts

; @original SetHitBoxCrouched051B 70:B4E2
; WHAT IT DOES: The crouched hit box: offset 9, 2; half size $0C by $17.
; HOW: Four stores.
; Entry: X the object. Exit: X kept; its callers read no register after it.
SetHitBoxCrouched051B:
    .a8
    .i8
    lda #$09
    sta OBJ_HITBOX_DX,x
    lda #$02
    sta OBJ_HITBOX_DY,x
    lda #$0C
    sta OBJ_HITBOX_HALF_W,x
    lda #$17
    sta OBJ_HITBOX_HALF_H,x
    rts

; @original LandThenBySubstate051B 70:B4F7
; WHAT IT DOES: Asks StopOnLanding with height 4, then goes to the substate's handler.
; HOW: A table of handlers (LandThenBySubstate051BSubstates) by the substate doubled. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Entry: X the object; Y and C as the dispatch left them (StopOnLanding's column and carry). Exit: as the substate's
; handler leaves them.
LandThenBySubstate051B:
    .a8
    .i8
    lda #$04
    CALL VecStopOnLanding
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
    .a16
    lda LandThenBySubstate051BSubstates,y
    sta <zTemp00
    sep #$20
    .a8
    lda <zTemp01                ; A the high byte, N and Z from it, as the original
    jmp (zTemp00)

; @original ThrowOnAnimation051B 70:B52F
; WHAT IT DOES: Steps the list at $B57A and clears the object when it ends; at frame $1D or later starts a thrown object
; in a free slot from $30, its kind and speeds by OBJ_FALL_LO, which counts the throws.
; HOW: FindFreeSlotFrom30, StartObjectAtPlace, speeds from a table, one step of movement for the new object. The new
; slot's speed words by the slot doubled in X, the table's two bytes held on the stack meanwhile.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
ThrowOnAnimation051B:
    .a8
    .i8
    SETLIST List_B57A
    CALL VecStepObjectFrames
    bne ThrowOnAnimation051B_at0
    JUMP VecClearObject
ThrowOnAnimation051B_at0:
    bcc ThrowOnAnimation051B_at1
    lda OBJ_FRAME,x
    cmp #$1D
    bcc ThrowOnAnimation051B_at1
    CALL VecFindFreeSlotFrom30
    bcc ThrowOnAnimation051B_at1
    lda #$15
    CALL VecSoundCommand
    phy
    lda OBJ_FALL_LO,x
    tay
    lda ThrowOnAnimation051BKinds,y
    ply
    CALL VecStartObjectAtPlace
    phx
    lda OBJ_FALL_LO,x
    asl a
    tax
    lda ThrowOnAnimation051BSpeeds,x
    pha
    lda ThrowOnAnimation051BSpeeds+1,x
    pha
    tya
    asl a
    tax
    pla
    sta OBJ_VY+1,x
    pla
    sta OBJ_VX+1,x
    plx
    SXY_KEEP
    CALL VecApplyVelocity
    SXY_KEEP
    inc OBJ_FALL_LO,x
ThrowOnAnimation051B_at1:
    rts

; @original BySubstate051B678 70:B678
; WHAT IT DOES: Goes to the substate's handler.
; HOW: A table of handlers (BySubstate051B678Substates) by the substate doubled. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Entry: X the object. Exit: as the handler leaves them.
BySubstate051B678:
    .a8
    .i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
    .a16
    lda BySubstate051B678Substates,y
    sta <zTemp00
    sep #$20
    .a8
    lda <zTemp01                ; A the high byte, N and Z from it, as the original
    jmp (zTemp00)

; @original BreakWhenCameraReaches051B 70:B6A1
; WHAT IT DOES: On the first screen, once its X reaches the column in OBJ_START_ARG's low digit: draws the tile script
; the high digit names, clears the next slot, starts four pieces ($B6ED), records the event, sound $81, and goes on as
; the broken thing.
; HOW: A compare of X high and X low / 16, then the calls in turn. No 16-bit quantity: the position's halves are tested one at a time (byte accesses, the slot doubled in Y).
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
BreakWhenCameraReaches051B:
    .a8
    .i8
    txa
    asl a
    tay
    lda OBJ_X+1,y               ; the position's high byte alone (byte data)
    bne BreakWhenCameraReaches051B_at0
    lda OBJ_START_ARG,x
    and #$0F
    sta <zTemp00
    lda OBJ_X,y                 ; the position's low byte alone
    lsr a
    lsr a
    lsr a
    lsr a
    cmp <zTemp00
    bcs BreakWhenCameraReaches051B_at0
    lda OBJ_START_ARG,x
    and #$70
    lsr a
    lsr a
    lsr a
    lsr a
    inc a
    ldy #$00
    CALL VecDrawTileScript
    txa
    tay
    iny
    CALL VecClearObjectInY
    CALL StartFourPiecesWithCount
    CALL VecRecordObjectEvent
    lda #$81
    CALL VecSoundCommand
    lda #$02
    sta OBJ_HITBOX_ON,x
    lda OBJ_LOOP_FLAGS,x
    ora #$40
    sta OBJ_LOOP_FLAGS,x
    lda #$0E
    sta OBJ_FRAME,x
    inc OBJ_SUBSTATE,x
BreakWhenCameraReaches051B_at0:
    rts

; @original HitThenByState051B730 70:B730
; WHAT IT DOES: Under state 4, a hit (OBJ_HIT_STATUS bit 7) restarts the animation, sets OBJ_PIECE_PLACE $20 and state
; 4; then goes to the state's handler.
; HOW: A table of handlers (HitThenByState051B730States) by the state doubled. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Entry: X the object. Exit: as the handler leaves them.
HitThenByState051B730:
    .a8
    .i8
    lda OBJ_STATE,x
    cmp #$04
    bcs HitThenByState051B730_at0
    lda OBJ_HIT_STATUS,x
    and #$80
    beq HitThenByState051B730_at0
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$20
    sta OBJ_PIECE_PLACE,x
    lda #$04
    sta OBJ_STATE,x
HitThenByState051B730_at0:
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda HitThenByState051B730States,y
    sta <zTemp00
    sep #$20
    .a8
    lda <zTemp01                ; A the high byte, N and Z from it, as the original
    jmp (zTemp00)

; @original StepListB819 70:B7C4
; WHAT IT DOES: Steps the list at $B819 and goes on at $B7CF.
; HOW: StepObjectFrames, then into LandWithSpeedsB7CF.
; Entry: X the object, Y as the dispatch left it (the frame list's step keeps it when it holds). Exit: X kept; no
; caller reads more (it ends an object's handler). It runs on into LandWithSpeedsB7CF.
StepListB819:
    .a8
    .i8
    SETLIST List_B819
    CALL VecStepObjectFrames

; @original LandWithSpeedsB7CF 70:B7CF
; WHAT IT DOES: Asks StopOnLanding with height 6. Against a wall sets OBJ_HIT_STATUS bit 7. On landing takes speeds from
; the row of four at $B83A that OBJ_WORK_D picks and, while it is under 5, counts it up, with sound $2C the first time.
; HOW: StopOnLanding with its flags kept by PHP and PLP across the wall test; 16-bit: OBJ_VX and OBJ_VY are word copies from the row (the slot doubled in X, X pushed and pulled).
; Entry: X the object; Y and C as the frame list's step left them (StopOnLanding's column and carry). Exit: X kept; no
; caller reads more (it ends an object's handler).
LandWithSpeedsB7CF:
    .a8
    .i8
    lda #$06
    CALL VecStopOnLanding
    php
    and #$02
    beq LandWithSpeedsB7CF_at0
    plp
    lda OBJ_HIT_STATUS,x
    ora #$80
    sta OBJ_HIT_STATUS,x
    rts
LandWithSpeedsB7CF_at0:
    plp
    bcc LandWithSpeedsB7CF_at2
    lda OBJ_PIECE_NEXT,x
    asl a
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda LandWithSpeedsB7CFSpeeds,y
    sta OBJ_VX,x                ; the speed pair: two word copies from the row
    lda LandWithSpeedsB7CFSpeeds+2,y
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    lda OBJ_PIECE_NEXT,x
    cmp #$05
    bcs LandWithSpeedsB7CF_at2
    lda OBJ_PIECE_NEXT,x
    bne LandWithSpeedsB7CF_at1
    lda #$2C
    CALL VecSoundCommand
LandWithSpeedsB7CF_at1:
    inc OBJ_PIECE_NEXT,x
LandWithSpeedsB7CF_at2:
    rts

; @original StepThenCountOutOrLand051B 70:B852
; WHAT IT DOES: Steps the list at $B86C; counts OBJ_PIECE_PLACE down and clears the object at zero, else goes on at
; $B7CF.
; HOW: No hit box meanwhile.
; Entry: X the object, Y as the dispatch left it (the frame list's step keeps it when it holds, and it reaches the
; calls after). Exit: X kept; no caller reads more (it ends an object's handler).
StepThenCountOutOrLand051B:
    .a8
    .i8
    stz OBJ_HITBOX_ON,x
    SETLIST List_B86C
    CALL VecStepObjectFrames
    dec OBJ_PIECE_PLACE,x
    bne StepThenCountOutOrLand051B_at0
    JUMP VecClearObject
StepThenCountOutOrLand051B_at0:
    jmp LandWithSpeedsB7CF

; @original CountBoxHitByState051B871 70:B871
; WHAT IT DOES: Counts OBJ_WORK_J up, sets the hit box ($B894), checks for a hit ($B8E7) and goes to the state's
; handler.
; HOW: A table of handlers (CountBoxHitByState051B871States) by the state doubled. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Entry: X the object. Exit: as the handler leaves them.
CountBoxHitByState051B871:
    .a8
    .i8
    inc OBJ_WORK_J,x
    jsr SetHitBoxByFrame051B894
    jsr State3WhenHit051B
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda CountBoxHitByState051B871States,y
    sta <zTemp00
    sep #$20
    .a8
    lda <zTemp01                ; A the high byte, N and Z from it, as the original
    jmp (zTemp00)

; @original SetHitBoxByFrame051B894 70:B894
; WHAT IT DOES: The hit box by the frame: none at frame 0, a long one at 5 and a longer one at 6, else the standing one.
; HOW: Compares and stores.
; Entry: X the object. Exit: X kept; CountBoxHitByState051B871 reads no register after it.
SetHitBoxByFrame051B894:
    .a8
    .i8
    lda OBJ_FRAME,x
    beq SetHitBoxByFrame051B894_at2
    cmp #$05
    beq SetHitBoxByFrame051B894_at0
    cmp #$06
    beq SetHitBoxByFrame051B894_at1
    lda #$F4
    sta OBJ_HITBOX_DX,x
    lda #$F0
    sta OBJ_HITBOX_DY,x
    lda #$1C
    sta OBJ_HITBOX_HALF_W,x
    lda #$28
    sta OBJ_HITBOX_HALF_H,x
    rts
SetHitBoxByFrame051B894_at0:
    lda #$D4
    sta OBJ_HITBOX_DX,x
    lda #$F8
    sta OBJ_HITBOX_DY,x
    lda #$3C
    sta OBJ_HITBOX_HALF_W,x
    lda #$10
    sta OBJ_HITBOX_HALF_H,x
    rts
SetHitBoxByFrame051B894_at1:
    lda #$C8
    sta OBJ_HITBOX_DX,x
    lda #$F8
    sta OBJ_HITBOX_DY,x
    lda #$48
    sta OBJ_HITBOX_HALF_W,x
    lda #$10
    sta OBJ_HITBOX_HALF_H,x
    rts
SetHitBoxByFrame051B894_at2:
    stz OBJ_HITBOX_HALF_W,x
    stz OBJ_HITBOX_HALF_H,x
    rts

; @original State3WhenHit051B 70:B8E7
; WHAT IT DOES: Under state 3, a hit (OBJ_HIT_STATUS bit 7) goes to state 3, substate 0.
; HOW: Two tests.
; Entry: X the object. Exit: X kept; CountBoxHitByState051B871 reads no register after it.
State3WhenHit051B:
    .a8
    .i8
    lda OBJ_STATE,x
    cmp #$03
    bcs State3WhenHit051B_at0
    lda OBJ_HIT_STATUS,x
    and #$80
    beq State3WhenHit051B_at0
    lda #$03
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
State3WhenHit051B_at0:
    rts

; @original LoadThenPartTwoSlotsOn051B 70:B8FE
; WHAT IT DOES: Loads the record, clears the slot two on and starts a kind $25 object there at this one's place.
; HOW: The calls in turn.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
LoadThenPartTwoSlotsOn051B:
    .a8
    .i8
    CALL VecLoadObjectRecord
    txa
    tay
    iny
    iny
    CALL VecClearObjectInY
    lda #$25
    CALL VecStartObjectAtPlace
    rts

; @original SwayThenState2_051B 70:B90E
; WHAT IT DOES: Every $40 counts of OBJ_WORK_J goes to state 2. Meanwhile steps the list at $B950 and, on frames that
; step, moves sideways by the speed OBJ_FALL_LO picks, turning every $20 moves.
; HOW: StepObjectFrames, ApplyVelocityX, a count in OBJ_SWOOP_SPEED_HI; 16-bit: OBJ_VX is one word store (the table byte as its high byte, low byte 0; the slot doubled in X, X pushed and pulled).
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
SwayThenState2_051B:
    .a8
    .i8
    lda OBJ_WORK_J,x
    and #$3F
    bne SwayThenState2_051B_at0
    lda #$02
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    rts
SwayThenState2_051B_at0:
    SETLIST List_B950
    CALL VecStepObjectFrames
    bcc SwayThenState2_051B_at1
    ldy OBJ_FALL_LO,x
    lda SwayThenState2_051BSpeeds,y
    phx
    pha
    txa
    asl a
    tax
    pla
    rep #$20
    .a16
    and #$00FF
    xba
    sta OBJ_VX,x                ; the speed word: the table byte as the high byte, low byte 0
    sep #$20
    .a8
    plx
    CALL VecApplyVelocityX
    inc OBJ_SWOOP_SPEED_HI,x
    lda OBJ_SWOOP_SPEED_HI,x
    cmp #$20
    bcc SwayThenState2_051B_at1
    lda OBJ_FALL_LO,x
    eor #$01
    sta OBJ_FALL_LO,x
    stz OBJ_SWOOP_SPEED_HI,x
SwayThenState2_051B_at1:
    rts

; @original BySubstate051B963 70:B963
; WHAT IT DOES: Goes to the substate's handler.
; HOW: A table of handlers (BySubstate051B963Substates) by the substate doubled. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Entry: X the object. Exit: as the handler leaves them.
BySubstate051B963:
    .a8
    .i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
    .a16
    lda BySubstate051B963Substates,y
    sta <zTemp00
    sep #$20
    .a8
    lda <zTemp01                ; A the high byte, N and Z from it, as the original
    jmp (zTemp00)

; @original NextAttackFromList051B 70:B97F
; WHAT IT DOES: Takes the next substate from the eight at $B99D, counted by OBJ_SWOOP_SPEED_LO; substate 0 means state 1.
; HOW: A table read; the animation restarts for another substate.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
NextAttackFromList051B:
    .a8
    .i8
    lda OBJ_SWOOP_SPEED_LO,x
    and #$07
    tay
    inc OBJ_SWOOP_SPEED_LO,x
    lda NextAttackFromList051BOrder,y
    sta OBJ_SUBSTATE,x
    bne NextAttackFromList051B_at0
    lda #$01
    sta OBJ_STATE,x
    rts
NextAttackFromList051B_at0:
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    rts

; @original SubstateThreeIfNear051B 70:B9A5
; WHAT IT DOES: Half the time, with the player within $70, goes to substate 3; else to the next substate.
; HOW: NextRandom bit 0, DistanceXToPlayer.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
SubstateThreeIfNear051B:
    .a8
    .i8
    CALL VecNextRandom
    and #$01
    beq SubstateThreeIfNear051B_at0
    CALL VecDistanceXToPlayer
    cmp #$70
    bcs SubstateThreeIfNear051B_at0
    lda #$03
    sta OBJ_SUBSTATE,x
    rts
SubstateThreeIfNear051B_at0:
    inc OBJ_SUBSTATE,x
    rts

; @original AnimateThenDropThree051B 70:B9BD
; WHAT IT DOES: Steps the list at $BA06. At its end goes to state 1. At step $0F sounds $25 and starts up to three kind
; $43 objects in free slots from $51, numbered 0 to 2 in OBJ_START_ARG.
; HOW: A walk over slots $51-$56 for empty ones.
; Entry: X the object, Y as the dispatch left it (the sound's Y when the frame list holds). Exit: X kept; no caller
; reads more (it ends an object's handler).
AnimateThenDropThree051B:
    .a8
    .i8
    SETLIST List_BA06
    CALL VecStepObjectFrames
    beq AnimateThenDropThree051B_at2
    lda OBJ_ANIM_STEP,x
    cmp #$0F
    bne AnimateThenDropThree051B_at3
    lda #$25
    CALL VecSoundCommand
    stz <zTemp00
    ldy #$51
AnimateThenDropThree051B_at0:
    lda OBJ_KIND,y
    bne AnimateThenDropThree051B_at1
    CALL VecClearObjectInY
    lda #$43
    CALL VecStartObjectAtPlace
    lda <zTemp00
    sta OBJ_START_ARG,y
    inc <zTemp00
    lda <zTemp00
    cmp #$03
    beq AnimateThenDropThree051B_at3
AnimateThenDropThree051B_at1:
    iny
    cpy #$57
    bcc AnimateThenDropThree051B_at0
    rts
AnimateThenDropThree051B_at2:
    stz OBJ_PIECE_PLACE,x
    lda #$01
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
AnimateThenDropThree051B_at3:
    rts
