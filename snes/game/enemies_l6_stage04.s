; Converted from asm/rondo/object/enemies_l6_stage04.s for the SA-1 (every routine of the file). Conventions: snes/game/CONVENTIONS.md,
; snes/game/player_input.s's head. Word fields of an object (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY, ScrollX...) are one word for the
; original's low and high byte arrays: reached with the slot doubled in Y (or in X where Y holds a table index).

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"

.export LoadThenBreakIntoThrownPiece, LoadThenStepListBreakAtFive, LoadOrFallAlongListByTimer, StepListByTimerWithGravity
.export LoadRecordA04, StartPhaseWhenScrolled, SetFirstObjectTimersThenCount, LoadThenSpawnWhileScrolling
.export StateSixOnStatusBit7, LoadThenStateByKindByte, StepListB37FThenNext, StepListB3B8ThenLand
.export StepListB37FUnlessFar, WalkTurnOrJumpOnLanding, SetHitBox0C18, ResetAnimThenNextPhase
.export StartPieceAtNextSlot, WalkWhileNearPlayer, StepListB66BToState2, DrawTileScriptByHighBits
.export StartFourPiecesWithCount, LandThenFaceAndRun, LoadRecordB04, FollowBlockWhileState5
.export StartJumpUpLeft, CopyScrollToTimer, LoadThenSinkAlongList, RandomTimer10
.export SpawnPointFromTables

.segment "CODE"
.a8
.i8



; @original LoadThenBreakIntoThrownPiece 70:AFC5
; WHAT IT DOES: In state 0 loads the object's record and sets sprite set 7, frame 1 and half height $16. Later it
; steps the animation list at $B018; once its hits taken reach 5 it records its event, becomes the kind in
; OBJ_START_ARG with OBJ_INVULN_TIMER $10 and state 0 and starts a kind $9C object in a free slot from $50 at its
; place, with Y speed $FA00 for one move along Y.
; HOW: LoadObjectRecord, StepObjectFrames, RecordObjectEvent, FindFreeSlotFrom50, StartObjectAtPlace, ApplyVelocityY.
; 16-bit: OBJ_X/Y/VX/VY as native words where both halves move together (slot doubled in Y or X); a half touched alone stays a byte access.
; Entry: X object, Y kept unless the step sets it. Exit: the last move, or the records' registers.
LoadThenBreakIntoThrownPiece:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    lda #$07
    sta OBJ_SPRITE_SET,x
    lda #$01
    sta OBJ_FRAME,x
    lda #$16
    sta OBJ_HITBOX_HALF_H,x
    rts
@at0:
    rep #$20
.a16
    lda #.loword(LoadThenBreakIntoThrownPieceListB018)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    lda OBJ_HIT_TAKEN,x
    cmp #$05
    bcc @at1
    CALL VecRecordObjectEvent
    lda OBJ_START_ARG,x
    sta OBJ_KIND,x
    lda #$10
    sta OBJ_INVULN_TIMER,x
    stz OBJ_STATE,x
    CALL VecFindFreeSlotFrom50
    bcc @at1
    lda #$9C
    CALL VecStartObjectAtPlace
    lda #$FA
    phx
    php
    pha
    tya
    asl a
    tax
    pla
    plp
    sta OBJ_VY+1,x
    XKEEP
    SXY_KEEP
    CALL VecApplyVelocityY
    phx
    php
    pha
    txa
    asl a
    tax
    pla
    plp
    stz OBJ_VY+1,x
    XKEEP
    SXY_KEEP
@at1:
    rts

; @original LoadThenStepListBreakAtFive 70:B02F
; WHAT IT DOES: In state 0 loads the object's record and sets sprite set 7 and frame 7. Later it steps the animation
; list at $B075; once its hits taken reach 5 it sends sound $82, records its event, becomes the kind in OBJ_START_ARG
; with OBJ_INVULN_TIMER $10 and state 0, and starts a kind $9B object in a free slot from $50 at its place. (The part
; after the compare ran in no script; it is written from the decoded bytes.)
; HOW: LoadObjectRecord, StepObjectFrames, SoundCommand, RecordObjectEvent, FindFreeSlotFrom50, StartObjectAtPlace.
; 16-bit: zTemp10 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X object, Y kept unless the step sets it. Exit: see the wrapper.
LoadThenStepListBreakAtFive:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    lda #$07
    sta OBJ_SPRITE_SET,x
    lda #$07
    sta OBJ_FRAME,x
    rts
@at0:
    rep #$20
.a16
    lda #.loword(LoadThenStepListBreakAtFiveListB075)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    lda OBJ_HIT_TAKEN,x
    cmp #$05
    bcc @at1
    lda #$82
    CALL VecSoundCommand
    CALL VecRecordObjectEvent
    lda OBJ_START_ARG,x
    sta OBJ_KIND,x
    lda #$10
    sta OBJ_INVULN_TIMER,x
    stz OBJ_STATE,x
    CALL VecFindFreeSlotFrom50
    bcc @at1
    lda #$9B
    JUMP VecStartObjectAtPlace
@at1:
    rts

; @original LoadOrFallAlongListByTimer 70:B0FE
; WHAT IT DOES: In state 0 loads the object's record and takes its two speeds from the four-byte rows of the table at
; $B125 by OBJ_WORK_D. Later it goes on as StepListByTimerWithGravity.
; HOW: LoadObjectRecord, table reads (bank 70); a tail jump into StepListByTimerWithGravity. 16-bit: OBJ_X/Y/VX/VY as native words where both halves move together (slot doubled in Y or X); a half touched alone stays a byte access.
; Entry: X object. Exit: state 0: the last table byte, Y the row; else as StepListByTimerWithGravity.
LoadOrFallAlongListByTimer:
.a8
.i8
    lda OBJ_STATE,x
    beq :+
    jmp StepListByTimerWithGravity
    :
    CALL VecLoadObjectRecord
    lda OBJ_WORK_D,x
    asl a
    asl a
    tay
    SLOT2X
    rep #$20
.a16
    lda LoadOrFallAlongListByTimerVxLos,y
    sta OBJ_VX,x
    lda LoadOrFallAlongListByTimerVyLos,y
    sta OBJ_VY,x
    sep #$20
.a8
    XKEEP
    rts

; @original StepListByTimerWithGravity 70:B135
; WHAT IT DOES: Steps the animation list the table at $B14D gives for OBJ_WORK_D, applies gravity without a limit and
; moves the object.
; HOW: Two table reads (bank 70), StepObjectFrames, ApplyGravityUnlimited, a tail jump into ApplyVelocity.
; 16-bit: zTemp10 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X object, Y overwritten. Exit: as ApplyVelocity.
StepListByTimerWithGravity:
.a8
.i8
    lda OBJ_WORK_D,x
    asl a
    tay
    rep #$20
.a16
    lda StepListByTimerWithGravityLists,y
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    CALL VecApplyGravityUnlimited
    JUMP VecApplyVelocity

; @original LoadRecordA04 70:B23D
; WHAT IT DOES: Loads the object's record.
; HOW: LoadObjectRecord.
; Entry: X object. Exit: as LoadObjectRecord.
LoadRecordA04:
.a8
.i8
    CALL VecLoadObjectRecord
    rts

; @original StartPhaseWhenScrolled 70:B241
; WHAT IT DOES: Once the level's X position high byte is 3 or more it clears the object in slot $41, clears the wave
; counter, sets OBJ_WORK_D to $5B, sets bit 1 of the hit attack flags and zTemp $3C to 1, and goes on to the next
; state.
; HOW: A compare, ClearObjectInY, stores, an INC.
; Entry: X object. Exit: the compare, or the new state's N and Z (A 1).
StartPhaseWhenScrolled:
.a8
.i8
    lda ScrollXHiScreen
    cmp #$03
    bcc @at0
    ldy #$41
    CALL VecClearObjectInY
    stz <zWaveCounter
    lda #$5B
    sta OBJ_WORK_D,x
    lda HitAttackFlags
    ora #$02
    sta HitAttackFlags
    lda #$01
    sta <zFadeActive
    inc OBJ_STATE,x
@at0:
    rts

; @original SetFirstObjectTimersThenCount 70:B264
; WHAT IT DOES: Clears the wave counter and sets the first object's OBJ_WORK_E to 4 and OBJ_WORK_F to $20 and the byte
; at $3BF0 to 2; counts OBJ_WORK_D down and at zero sets zTemp $8C to $80, zTemp $38 to 3 and clears the hit attack
; flags.
; HOW: Stores, DEC.
; Entry: X object. Exit: the count, or A 3 at zero.
SetFirstObjectTimersThenCount:
.a8
.i8
    stz <zWaveCounter
    lda #$04
    sta OBJ_WORK_E
    lda #$02
    sta PlayerStartPose
    lda #$20
    sta OBJ_WORK_F
    dec OBJ_WORK_D,x
    bne @at0
    lda #$80
    sta <zField8C
    lda #$03
    sta <zSubStep
    stz HitAttackFlags
@at0:
    rts

; @original LoadThenSpawnWhileScrolling 70:B286
; WHAT IT DOES: In state 0 loads the object's record and looks for a free pair of slots. Later, while the screen
; scrolls right, it counts the 16-bit timer OBJ_WORK_D:OBJ_WORK_E down; at zero it looks in slots $30, $32 and $34 for
; one whose two kind bytes are zero, clears that object, starts a kind $22 object there at its place and sets its
; timer from a four-entry table at $B2DF by a random number.
; HOW: LoadObjectRecord, a 16-bit subtract, a search loop, ClearObjectInY, StartObjectAtPlace, NextRandom.
; Entry: X object. Exit: the last test or load.
LoadThenSpawnWhileScrolling:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    bra @at1
    rts
@at0:
    lda ScrollSpeedX
    beq @at2
    bmi @at2
    lda OBJ_WORK_D,x
    ora OBJ_WORK_E,x
    beq @at1
    lda OBJ_WORK_E,x
    sec
    sbc #$01
    sta OBJ_WORK_E,x
    lda OBJ_WORK_D,x
    sbc #$00
    sta OBJ_WORK_D,x
    rts
@at1:
    ldy #$30
@at4:
    lda OBJ_KIND,y
    ora OBJ_KIND+1,y
    beq @at3
    iny
    iny
    cpy #$36
    bcc @at4
    rts
@at3:
    CALL VecClearObjectInY
    lda #$22
    CALL VecStartObjectAtPlace
    CALL VecNextRandom
    and #$03
    asl a
    tay
    lda LoadThenSpawnWhileScrollingWorkEs,y
    sta OBJ_WORK_E,x
    lda LoadThenSpawnWhileScrollingWorkEs+1,y
    sta OBJ_WORK_D,x
@at2:
    rts

; @original StateSixOnStatusBit7 70:B30D
; WHAT IT DOES: An object in a state under 6 whose OBJ_HIT_STATUS has bit 7 set goes to state 6 and clears
; OBJ_SUBSTATE.
; HOW: A compare, a test, two stores.
; Entry: X object. Exit: the compare, the test, or A 6.
StateSixOnStatusBit7:
.a8
.i8
    lda OBJ_STATE,x
    cmp #$06
    bcs @at0
    lda OBJ_HIT_STATUS,x
    and #$80
    beq @at0
    lda #$06
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at0:
    rts

; @original LoadThenStateByKindByte 70:B324
; WHAT IT DOES: Loads the object's record and sets OBJ_SUBSTATE to 1; then by OBJ_START_ARG: zero leaves it; positive
; goes to state 5 with OBJ_SUBSTATE 0; negative clears OBJ_HITBOX_ON and bit 6 of OBJ_LOOP_FLAGS and goes to state 4
; with OBJ_SUBSTATE 0.
; HOW: LoadObjectRecord, tests, stores.
; Entry: X object. Exit: A the state, or OBJ_START_ARG when zero.
LoadThenStateByKindByte:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$01
    sta OBJ_SUBSTATE,x
    lda OBJ_START_ARG,x
    beq @at0
    bmi @at1
    lda #$05
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at0:
    rts
@at1:
    stz OBJ_HITBOX_ON,x
    lda OBJ_LOOP_FLAGS,x
    and #$BF
    sta OBJ_LOOP_FLAGS,x
    lda #$04
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    rts

; @original StepListB37FThenNext 70:B368
; WHAT IT DOES: Steps the animation list at $B37F; when it ends, the object's animation step and timer are cleared and
; it goes to the next OBJ_SUBSTATE.
; HOW: StepObjectFrames, then stores and an increment.
; 16-bit: zTemp10 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X object, Y kept unless the step sets it. Exit: the step, or the new OBJ_SUBSTATE's N and Z when the list
; ended.
StepListB37FThenNext:
.a8
.i8
    rep #$20
.a16
    lda #.loword(StepListB37FThenNextListB37F)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    bne @at0
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original StepListB3B8ThenLand 70:B392
; WHAT IT DOES: Steps the animation list at $B3B8, then asks StopOnLanding with a probe height of 4; on landing the
; object gets an X speed of $FEE0, clears its animation step and timer and goes to the next OBJ_SUBSTATE.
; HOW: StepObjectFrames, StopOnLanding, stores, an INC. 16-bit: OBJ_X/Y/VX/VY as native words where both halves move together (slot doubled in Y or X); a half touched alone stays a byte access.
; Entry: X object, Y the probe's column kept unless the step sets it, C passed on. Exit: the mover's registers, then
; the new OBJ_SUBSTATE's N and Z when landed.
StepListB3B8ThenLand:
.a8
.i8
    rep #$20
.a16
    lda #.loword(StepListB3B8ThenLandListB3B8)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    lda #$04
    CALL VecStopOnLanding
    bcc @at0
    txa
    asl a
    tay
    rep #$20
.a16
    lda #$FEE0
    sta OBJ_VX,y
    sep #$20
.a8
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original StepListB37FUnlessFar 70:B3C3
; WHAT IT DOES: When the object's X high byte is not zero, or when the animation list at $B37F ends, clears its
; animation step and timer, goes on to the next state and clears OBJ_SUBSTATE.
; HOW: StepObjectFrames, stores, an INC. 16-bit: OBJ_X/Y/VX/VY as native words where both halves move together (slot doubled in Y or X); a half touched alone stays a byte access.
; Entry: X object, Y kept unless the step sets it. Exit: the test or the step, or the new state's N and Z.
StepListB37FUnlessFar:
.a8
.i8
    phy
    php
    pha
    txa
    asl a
    tay
    pla
    plp
    lda OBJ_X+1,y
    YKEEP
    bne @at0
    rep #$20
.a16
    lda #.loword(StepListB37FUnlessFarListB37F)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    bne @at1
@at0:
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at1:
    rts

; @original WalkTurnOrJumpOnLanding 70:B3E2
; WHAT IT DOES: When OBJ_WORK_F's low five bits are zero and the player is within $24 along X and $1C along Y, the
; object faces the player's side (bit 0 of SideOfPlayer) in OBJ_WORK_G, clears its animation step and timer and goes
; to state 3. Otherwise it steps the animation list at $B45E and, on a changed frame, asks MoveAndLand with a probe
; height of 4: a wall hit gives it a Y speed of $FC80 and X speed of $FF00 and state 1; a floor stop clears its
; speeds; both clear the animation step and timer, with OBJ_SUBSTATE 0 or 1.
; HOW: DistanceXToPlayer, DistanceYToPlayer, SideOfPlayer, StepObjectFrames, MoveAndLand, stores. 16-bit: OBJ_X/Y/VX/VY as native words where both halves move together (slot doubled in Y or X); a half touched alone stays a byte access.
; Entry: X object, Y the column kept unless the step sets it. Exit: see the wrapper.
WalkTurnOrJumpOnLanding:
.a8
.i8
    lda OBJ_WORK_F,x
    and #$1F
    bne @at0
    CALL VecDistanceXToPlayer
    cmp #$24
    bcs @at0
    CALL VecDistanceYToPlayer
    cmp #$1C
    bcs @at0
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_WORK_G,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$03
    sta OBJ_STATE,x
    rts
@at0:
    rep #$20
.a16
    lda #.loword(WalkTurnOrJumpOnLandingListB45E)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    bcc @at1
    lda #$04
    CALL VecMoveAndLand
    bcs @at2
    and #$01
    beq @at3
@at1:
    rts
@at2:
    txa
    asl a
    tay
    rep #$20
.a16
    lda #$FC80
    sta OBJ_VY,y
    lda #$FF00
    sta OBJ_VX,y
    sep #$20
.a8
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$01
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    rts
@at3:
    txa
    asl a
    tay
    rep #$20
.a16
    lda #$0000
    sta OBJ_VX,y
    sep #$20
.a8
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$01
    sta OBJ_STATE,x
    lda #$01
    sta OBJ_SUBSTATE,x
    rts

; @original SetHitBox0C18 70:B4BF
; WHAT IT DOES: Sets the object's hit box: X offset 0, half width $0C, half height $18.
; HOW: Three stores.
; Entry: X object. Exit: A $18, N and Z from it.
SetHitBox0C18:
.a8
.i8
    stz OBJ_HITBOX_DX,x
    lda #$0C
    sta OBJ_HITBOX_HALF_W,x
    lda #$18
    sta OBJ_HITBOX_HALF_H,x
    rts

; @original ResetAnimThenNextPhase 70:B514
; WHAT IT DOES: Clears OBJ_HITBOX_ON and the animation step and timer, sets OBJ_WORK_D to 4 and goes on to the next
; OBJ_SUBSTATE.
; HOW: Stores and an INC.
; Entry: X object. Exit: A 4, N and Z from the new OBJ_SUBSTATE.
ResetAnimThenNextPhase:
.a8
.i8
    stz OBJ_HITBOX_ON,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$04
    sta OBJ_WORK_D,x
    inc OBJ_SUBSTATE,x
    rts

; @original StartPieceAtNextSlot 70:B5CD
; WHAT IT DOES: Clears the object in the slot after this one, starts a kind $32 object there at this object's place
; and goes on to the next OBJ_SUBSTATE.
; HOW: ClearObjectInY, StartObjectAtPlace, an INC.
; Entry: X object. Exit: A the last byte copied, Y the slot after; N and Z from the new OBJ_SUBSTATE.
StartPieceAtNextSlot:
.a8
.i8
    txa
    tay
    iny
    CALL VecClearObjectInY
    lda #$32
    CALL VecStartObjectAtPlace
    inc OBJ_SUBSTATE,x
    rts

; @original WalkWhileNearPlayer 70:B5DC
; WHAT IT DOES: Counts toward the end of a walk: when the player is within $60 along X and $20 along Y, or when
; OBJ_WORK_F's low nibble is zero and OBJ_START_ARG counts down to zero, it clears its animation step and timer and
; goes on to the next OBJ_SUBSTATE. Otherwise it flips OBJ_WORK_G when OBJ_WORK_F is zero, steps the animation list at
; $B62F and, on a changed frame, takes its X speed from the table at $B644 by OBJ_WORK_G and moves along X.
; HOW: DistanceXToPlayer, DistanceYToPlayer, tests, StepObjectFrames, ApplyVelocityX. 16-bit: OBJ_X/Y/VX/VY as native words where both halves move together (slot doubled in Y or X); a half touched alone stays a byte access.
; Entry: X object, Y kept unless the step sets it. Exit: the last test or step.
WalkWhileNearPlayer:
.a8
.i8
    CALL VecDistanceXToPlayer
    cmp #$60
    bcs @at0
    CALL VecDistanceYToPlayer
    cmp #$20
    bcc @at1
@at0:
    lda OBJ_WORK_F,x
    and #$0F
    bne @at2
    dec OBJ_START_ARG,x
    bne @at2
@at1:
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_SUBSTATE,x
    rts
@at2:
    lda OBJ_WORK_F,x
    bne @at3
    lda OBJ_WORK_G,x
    eor #$01
    sta OBJ_WORK_G,x
@at3:
    rep #$20
.a16
    lda #.loword(WalkWhileNearPlayerListB62F)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    bcc @off52
    lda OBJ_WORK_G,x
    asl a
    tay
    SLOT2X
    rep #$20
.a16
    lda WalkWhileNearPlayerVxLos,y
    sta OBJ_VX,x
    sep #$20
.a8
    XKEEP
    CALL VecApplyVelocityX
@off52:
    rts

; @original StepListB66BToState2 70:B648
; WHAT IT DOES: Steps the animation list at $B66B; when it ends the object gets an X speed of $FEE0, clears OBJ_WORK_G
; and OBJ_SUBSTATE and goes to state 2.
; HOW: StepObjectFrames, stores. 16-bit: OBJ_X/Y/VX/VY as native words where both halves move together (slot doubled in Y or X); a half touched alone stays a byte access.
; Entry: X object, Y kept unless the step sets it. Exit: the step, or A 2 when the list ended.
StepListB66BToState2:
.a8
.i8
    rep #$20
.a16
    lda #.loword(StepListB66BToState2ListB66B)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    bne @at0
    SLOT2X
    rep #$20
.a16
    lda #$FEE0
    sta OBJ_VX,x
    sep #$20
.a8
    XKEEP
    stz OBJ_WORK_G,x
    lda #$02
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at0:
    rts

; @original DrawTileScriptByHighBits 70:B690
; WHAT IT DOES: Draws the tile script of group 0 numbered by bits 4 to 6 of OBJ_START_ARG (as 0 to 7) and goes on to
; the next OBJ_SUBSTATE.
; HOW: DrawTileScript, an INC.
; Entry: X object. Exit: the tile script's registers, then N and Z from the new OBJ_SUBSTATE.
DrawTileScriptByHighBits:
.a8
.i8
    lda OBJ_START_ARG,x
    and #$70
    lsr a
    lsr a
    lsr a
    lsr a
    ldy #$00
    CALL VecDrawTileScript
    inc OBJ_SUBSTATE,x
    rts

; @original StartFourPiecesWithCount 70:B6ED
; WHAT IT DOES: Starts up to four kind $33 objects at this object's place, each in a free slot from $30, and gives
; each its number (0 to 3) as OBJ_WORK_D.
; HOW: A loop of FindFreeSlotFrom30, StartObjectAtPlace and a counter in zTemp00.
; Entry: X object. Exit: the last compare, or as FindFreeSlotFrom30 when no slot was free.
StartFourPiecesWithCount:
.a8
.i8
    stz <zTemp00
@at1:
    CALL VecFindFreeSlotFrom30
    bcc @at0
    lda #$33
    CALL VecStartObjectAtPlace
    lda <zTemp00
    sta OBJ_WORK_D,y
    inc <zTemp00
    lda <zTemp00
    cmp #$04
    bcc @at1
@at0:
    rts

; @original LandThenFaceAndRun 70:B707
; WHAT IT DOES: Asks StopOnLanding with a probe height of 4; on landing the object faces the player (bit 0 of
; SideOfPlayer), takes an X speed from the table at $B3BF by that side, clears OBJ_WORK_G and OBJ_SUBSTATE and goes to
; state 2.
; HOW: StopOnLanding, SideOfPlayer, table reads (bank 70), stores. 16-bit: OBJ_X/Y/VX/VY as native words where both halves move together (slot doubled in Y or X); a half touched alone stays a byte access.
; Entry: X object, Y the probe's column, C passed on. Exit: the mover's registers, then A 2 when landed.
LandThenFaceAndRun:
.a8
.i8
    lda #$04
    CALL VecStopOnLanding
    bcc @at0
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
    asl a
    tay
    SLOT2X
    rep #$20
.a16
    lda LandThenFaceAndRunVxLos,y
    sta OBJ_VX,x
    sep #$20
.a8
    XKEEP
    stz OBJ_WORK_G,x
    lda #$02
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at0:
    rts

; @original LoadRecordB04 70:B76A
; WHAT IT DOES: Loads the object's record.
; HOW: LoadObjectRecord.
; Entry: X object. Exit: as LoadObjectRecord.
LoadRecordB04:
.a8
.i8
    CALL VecLoadObjectRecord
    rts

; @original FollowBlockWhileState5 70:B76E
; WHAT IT DOES: When the object before this one in the table is not in state 5 it sets bit 7 of OBJ_HIT_STATUS and
; stops. Otherwise it takes that object's place (CopyObjectPlaceBack), sets its speed to $0C00 in X and $E400 in Y (X
; $F600 and Y $DC00 and the next state when the object before it has frame $15), moves once and clears the speeds.
; (The first part ran in no script; it is written from the bytes.)
; HOW: CopyObjectPlaceBack, stores, ApplyVelocity. 16-bit: OBJ_X/Y/VX/VY as native words where both halves move together (slot doubled in Y or X); a half touched alone stays a byte access.
; Entry: X object. Exit: the last clear (all registers as ApplyVelocity left them but A, N and Z).
FollowBlockWhileState5:
.a8
.i8
    lda OBJ_KIND+87,x
    cmp #$05
    beq @at0
    lda OBJ_HIT_STATUS,x
    ora #$80
    sta OBJ_HIT_STATUS,x
    rts
@at0:
    txa
    tay
    dey
    CALL VecCopyObjectPlaceBack
    lda #$0C
    xba
    txa
    asl a
    tay
    xba
    sta OBJ_VX+1,y
    lda #$E4
    xba
    txa
    asl a
    tay
    xba
    sta OBJ_VY+1,y
    lda OBJ_SPRITE_SET+87,x
    cmp #$15
    bne @off34
    lda #$F6
    xba
    txa
    asl a
    tay
    xba
    sta OBJ_VX+1,y
    lda #$DC
    xba
    txa
    asl a
    tay
    xba
    sta OBJ_VY+1,y
    inc OBJ_STATE,x
@off34:
    CALL VecApplyVelocity
    phx
    php
    pha
    txa
    asl a
    tax
    pla
    plp
    stz OBJ_VX+1,x
    XKEEP
    phx
    php
    pha
    txa
    asl a
    tax
    pla
    plp
    stz OBJ_VY+1,x
    XKEEP
    rts

; @original StartJumpUpLeft 70:B7AC
; WHAT IT DOES: Sets the object's speed to $FE80 in X and $FC80 in Y (high bytes $FE and $FC) and goes on to the next
; state.
; HOW: Stores and an INC. 16-bit: OBJ_X/Y/VX/VY as native words where both halves move together (slot doubled in Y or X); a half touched alone stays a byte access.
; Entry: X object. Exit: A $80, N and Z from the new state.
StartJumpUpLeft:
.a8
.i8
    txa
    asl a
    tay
    rep #$20
.a16
    lda #$FE80
    sta OBJ_VX,y
    lda #$FC80
    sta OBJ_VY,y
    sep #$20
.a8
    inc OBJ_STATE,x
    rts

; @original CopyScrollToTimer 71:C4E8
; WHAT IT DOES: Sets the object's OBJ_WORK_D to the scroll's X fraction of slot 4 and then to its X low of slot 4 (the
; second store stays).
; HOW: Two reads and two stores.
; Entry: X object. Exit: A the scroll X low, N and Z from it.
CopyScrollToTimer:
.a8
.i8
    lda ScrollXFrac+4
    sta OBJ_WORK_D,x
    lda ScrollX+8
    sta OBJ_WORK_D,x
    rts

; @original LoadThenSinkAlongList 71:C890
; WHAT IT DOES: In state 0 loads the object's record, sets OBJ_SPRITE_FLIP to $80, keeps its Y low in OBJ_WORK_D and
; gives OBJ_ANIM_STEP a random $00 to $0F. Each frame it adds $FE80 to its Y position (fraction and low byte) and
; steps the animation list at $C8D0; when the list ends it puts its Y low back from OBJ_WORK_D.
; HOW: LoadObjectRecord, NextRandom, a 16-bit add, StepObjectFrames. 16-bit: OBJ_X/Y/VX/VY as native words where both halves move together (slot doubled in Y or X); a half touched alone stays a byte access.
; Entry: X object, Y kept unless the step sets it. Exit: the step, or the load of OBJ_WORK_D when the list ended.
LoadThenSinkAlongList:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    lda #$80
    sta OBJ_SPRITE_FLIP,x
    phy
    php
    pha
    txa
    asl a
    tay
    pla
    plp
    lda OBJ_Y,y
    YKEEP
    sta OBJ_WORK_D,x
    CALL VecNextRandom
    and #$0F
    sta OBJ_ANIM_STEP,x
@at0:
    lda OBJ_Y_FRAC,x
    clc
    adc #$80
    sta OBJ_Y_FRAC,x
    phy
    php
    pha
    txa
    asl a
    tay
    pla
    plp
    lda OBJ_Y,y
    YKEEP
    adc #$FE
    phy
    php
    pha
    txa
    asl a
    tay
    pla
    plp
    sta OBJ_Y,y
    YKEEP
    rep #$20
.a16
    lda #.loword(LoadThenSinkAlongListListC8D0)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    bne @at1
    lda OBJ_WORK_D,x
    phy
    php
    pha
    txa
    asl a
    tay
    pla
    plp
    sta OBJ_Y,y
    YKEEP
@at1:
    rts

; @original RandomTimer10 71:C909
; WHAT IT DOES: Sets the object's timer OBJ_WORK_D to a random number from 0 to 15 plus 16.
; HOW: NextRandom.
; Entry: X object. Exit: A the timer, N, Z, C and V from the add.
RandomTimer10:
.a8
.i8
    CALL VecNextRandom
    and #$0F
    clc
    adc #$10
    sta OBJ_WORK_D,x
    rts

; @original SpawnPointFromTables 71:C915
; WHAT IT DOES: Counts OBJ_WORK_D down; at zero it gives itself a new timer (RandomTimer10), finds a free slot from
; $30 and there starts a kind $AF object with this object's OBJ_START_ARG, placed from the table at $C99A by that byte
; and OBJ_WORK_E's low three bits (four bytes a row: X low, X high, Y low, Y high; the X and Y low plus a random 0 to
; 7), and OBJ_WORK_E low two bits; then counts OBJ_WORK_E up.
; HOW: RandomTimer10, FindFreeSlotFrom30, table reads (bank 70), NextRandom twice. 16-bit: OBJ_X/Y/VX/VY as native words where both halves move together (slot doubled in Y or X); a half touched alone stays a byte access.
; Entry: X object. Exit: the new OBJ_WORK_E's N and Z, Y the new slot; or the count.
SpawnPointFromTables:
.a8
.i8
    dec OBJ_WORK_D,x
    beq :+
    jmp @at0
    :
    jsr RandomTimer10
    CALL VecFindFreeSlotFrom30
    bcs :+
    jmp @at0
    :
    lda #$AF
    sta OBJ_KIND,y
    phx
    lda OBJ_START_ARG,x
    sta OBJ_START_ARG,y
    sta <zTemp10
    lda OBJ_WORK_E,x
    and #$07
    asl a
    asl a
    ldx <zTemp10
    clc
    adc SpawnPointFromTablesXLoAdds,x
    tax
    tya
    asl a
    tay
    rep #$20
.a16
    lda SpawnPointFromTablesXLos,x
    sta OBJ_X,y
    lda SpawnPointFromTablesYLos,x
    sta OBJ_Y,y
    sep #$20
.a8
    plx
    CALL VecNextRandom
    and #$07
    clc
    adc OBJ_X,y
    sta OBJ_X,y
    CALL VecNextRandom
    and #$07
    clc
    adc OBJ_Y,y
    sta OBJ_Y,y
    tya
    lsr a
    tay
    lda OBJ_WORK_E,x
    and #$03
    sta OBJ_WORK_E,y
    inc OBJ_WORK_E,x
@at0:
    rts

; @disc load scene 21
; @disc bytes LoadThenBreakIntoThrownPieceListB018 70:B018 24
; @disc bytes LoadThenStepListBreakAtFiveListB075 70:B075 10
; @disc bytes LoadOrFallAlongListByTimerVxLos 70:B125 16
; @disc bytes LoadOrFallAlongListByTimerVyLos 70:B127 16
; @disc ptrs StepListByTimerWithGravityLists 70:B14D 4
; @disc bytes StepListByTimerWithGravityListsListB155 70:B155 14
; @disc bytes StepListByTimerWithGravityListsListB162 70:B162 14
; @disc bytes StepListByTimerWithGravityListsListB16F 70:B16F 20
; @disc bytes StepListByTimerWithGravityListsListB182 70:B182 20
; @disc bytes LoadThenSpawnWhileScrollingWorkEs 70:B2DF 16
; @disc bytes StepListB37FThenNextListB37F 70:B37F 20
; @disc bytes StepListB3B8ThenLandListB3B8 70:B3B8 8
; @disc bytes StepListB37FUnlessFarListB37F 70:B37F 20
; @disc bytes WalkTurnOrJumpOnLandingListB45E 70:B45E 24
; @disc bytes WalkWhileNearPlayerListB62F 70:B62F 22
; @disc bytes WalkWhileNearPlayerVxLos 70:B644 16
; @disc bytes StepListB66BToState2ListB66B 70:B66B 14
; @disc bytes LandThenFaceAndRunVxLos 70:B3BF 16
; @disc bytes LoadThenSinkAlongListListC8D0 71:C8D0 50
; @disc bytes SpawnPointFromTablesXLoAdds 71:C97A 16
; @disc bytes SpawnPointFromTablesXLos 71:CA99 115
; @disc bytes SpawnPointFromTablesYLos 71:CA9B 113
