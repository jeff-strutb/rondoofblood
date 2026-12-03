; Stage 2's object handlers, the second part: asm/rondo/object/stage02_objects_b.s (the overlay of sectors 051B and 051C, its
; routines from $BA29 to $BDCE) converted for the SA-1. Conventions: snes/game/CONVENTIONS.md; the layout of the tables and
; lists is described at the head of snes/game/stage02_objects_a.s.

.p816
.include "state.inc"
.include "slot.inc"

.export SoundThenNextSubstate051B, SoundAtStepNine051B, BySubstate051BBA7A, StartFortyCountAndCountNext051B
.export SinkWhileCounting051B, DripByWaveCounter051B, ByState051BBB29, LoadWithBoxAndCount051BBB41
.export FollowTwoBelowAndStep051B, RiseAndExpire051B, WaterLevelByDistance051B, ByState051BBBF1
.export LaunchByStartArgAngle051B, FlyUntilTerrain051B, StepThenClear051BBC75, SpawnWhileSlot16Absent051B
.export StepThenByState051BBCD9, StepListBCFE051B, ScrollShortOfRightEnd051B, EnterFromEdgeBySide051B
.export BobOnCosine051B, CountHitThenByState051BBD9E, State11WhenHit051BBDCE

.segment "CODE"
.a8
.i8

; @disc load stage 2
; @disc bytes List_BA59 70:BA59 33
; @disc code BySubstate051BBA7ASubstates 70:BA8C 2
; @disc bytes DripByWaveCounter051BTimes 70:BB11 8
; @disc bytes DripByWaveCounter051BSpeeds 70:BB19 16
; @disc code ByState051BBB29States 70:BB3B 3
; @disc bytes List_BB67 70:BB67 17
; @disc bytes WaterLevelByDistance051BLevels 70:BBB1 64
; @disc code ByState051BBBF1States 70:BC03 3
; @disc bytes LaunchByStartArgAngle051BAngles 70:BC2B 3
; @disc bytes List_BC6C 70:BC6C 9
; @disc bytes List_BC86 70:BC86 15
; @disc code StepThenByState051BBCD9States 70:BCEE 2
; @disc bytes List_BCFE 70:BCFE 9
; @disc code CountHitThenByState051BBD9EStates 70:BDB6 12 pick=BFCA:BySubstate051BBFCA,BF4F:DecideByDistance051B,BDE5:BurstIntoTwoPieces051B

; zTemp10-11 the animation list (a native address)
.macro SETLIST list
    lda #<list
    sta <zTemp10
    lda #>list
    sta <zTemp11
.endmacro

; The byte `array`+`off` of the word of the slot X (off 1 the high byte), by X doubled and put back: A the byte,
; N and Z from it; C, V and D kept, X and Y kept.
.macro LDA_WB array, off
    php
    phx
    txa
    asl a
    tax
    lda array+off,x
    plx
    plp
    ora #$00
.endmacro

; @original SoundThenNextSubstate051B 70:BA29
; WHAT IT DOES: Sound $1F when on the first screen, then the next substate.
; HOW: SoundIfOnFirstScreen.
; Entry: X the object, Y as the dispatch left it (it reaches the calls below). Exit: X kept; no caller reads more (it
; ends an object's handler).
SoundThenNextSubstate051B:
.a8
.i8
    lda #$1F
    CALL VecSoundIfOnFirstScreen
    inc OBJ_SUBSTATE,x
    rts

; @original SoundAtStepNine051B 70:BA32
; WHAT IT DOES: Steps the list at $BA59; at its end goes to state 1; at step 9 sounds $1A.
; HOW: StepObjectFrames and a test of OBJ_ANIM_STEP.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
SoundAtStepNine051B:
.a8
.i8
    SETLIST List_BA59
    CALL VecStepObjectFrames
    beq SoundAtStepNine051B_at0
    bcc SoundAtStepNine051B_at1
    lda OBJ_ANIM_STEP,x
    cmp #$09
    bne SoundAtStepNine051B_at1
    lda #$1A
    JUMP VecSoundCommand
SoundAtStepNine051B_at0:
    stz OBJ_WORK_E,x
    lda #$01
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
SoundAtStepNine051B_at1:
    rts

; @original BySubstate051BBA7A 70:BA7A
; WHAT IT DOES: Goes to the substate's handler.
; HOW: A table of handlers (BySubstate051BBA7ASubstates) by the substate doubled.
; Entry: X the object. Exit: as the handler leaves them.
BySubstate051BBA7A:
.a8
.i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    lda BySubstate051BBA7ASubstates,y
    sta <zTemp00
    lda BySubstate051BBA7ASubstates+1,y
    sta <zTemp01
    jmp (zTemp00)

; @original StartFortyCountAndCountNext051B 70:BA90
; WHAT IT DOES: No hit box, the animation from its start, a count of $40, the state of the slot two on counted up,
; next substate.
; HOW: Stores.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
StartFortyCountAndCountNext051B:
.a8
.i8
    stz OBJ_HITBOX_ON,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$40
    sta OBJ_WORK_D,x
    inc OBJ_STATE+2,x
    inc OBJ_SUBSTATE,x
    rts

; @original SinkWhileCounting051B 70:BAA5
; WHAT IT DOES: Counts OBJ_WORK_D out and clears the object at zero. Until then draws it with attribute bit 4, moves it
; down, adds 2 to its Y speed, moves it again and drops water drops ($BAD1).
; HOW: ApplyVelocityY twice around the speed's increase (OBJ_VY one 16-bit add, the slot doubled in X); the add's A, N, Z are dead (a call follows).
; Entry: X the object. Exit: X as DripByWaveCounter051B leaves it (the object, read back from zClimbStepBefore when a
; drop started); no caller reads more (it ends an object's handler).
SinkWhileCounting051B:
.a8
.i8
    dec OBJ_WORK_D,x
    bne SinkWhileCounting051B_at0
    CALL VecClearObject
    rts
SinkWhileCounting051B_at0:
    lda OBJ_SPRITE_ATTR,x
    ora #$10
    sta OBJ_SPRITE_ATTR,x
    CALL VecApplyVelocityY
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda OBJ_VY,x
    clc
    adc #$0002
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    CALL VecApplyVelocityY
    jsr DripByWaveCounter051B
    rts

; @original DripByWaveCounter051B 70:BAD1
; WHAT IT DOES: When the wave counter's low six bits match one of the eight values at $BB11, starts a kind $9E object in
; a free slot from $30 with the speeds of that value's row, sound $15 on the first screen, and moves it one step.
; HOW: A search of the table; X kept in zClimbStepBefore and the row in zBurstCount. The new slot's speed words by
; the slot doubled in X, the table's two bytes held on the stack meanwhile; X is the row doubled again for the swap.
; Entry: X the object. Exit: X the object, or, when a drop started, the byte read back from zClimbStepBefore (where it
; was kept); SinkWhileCounting051B reads it as the object loop's X.
DripByWaveCounter051B:
.a8
.i8
    ldy #$00
DripByWaveCounter051B_at0:
    lda <zWaveCounter
    and #$3F
    cmp DripByWaveCounter051BTimes,y
    beq DripByWaveCounter051B_at1
    iny
    cpy #$08
    bcc DripByWaveCounter051B_at0
    rts
DripByWaveCounter051B_at1:
    stx <zClimbStepBefore
    sty <zBurstCount
    CALL VecFindFreeSlotFrom30
    bcc DripByWaveCounter051B_at3
    LDA_WB OBJ_X, 1
    bne DripByWaveCounter051B_at2
    lda #$15
    CALL VecSoundIfOnFirstScreen
DripByWaveCounter051B_at2:
    lda #$9E
    CALL VecStartObjectAtPlace
    lda <zBurstCount
    asl a
    tax
    lda DripByWaveCounter051BSpeeds,x
    pha
    lda DripByWaveCounter051BSpeeds+1,x
    pha
    tya
    asl a
    tax
    pla
    sta OBJ_VY+1,x
    pla
    sta OBJ_VX+1,x
    lda <zBurstCount
    asl a
    tax
    SXY_KEEP
    CALL VecApplyVelocity
    SXY_KEEP
    ldx <zClimbStepBefore
DripByWaveCounter051B_at3:
    rts

; @original ByState051BBB29 70:BB29
; WHAT IT DOES: Goes to the state's handler.
; HOW: A table of handlers (ByState051BBB29States) by the state doubled.
; Entry: X the object. Exit: as the handler leaves them.
ByState051BBB29:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    lda ByState051BBB29States,y
    sta <zTemp00
    lda ByState051BBB29States+1,y
    sta <zTemp01
    jmp (zTemp00)

; @original LoadWithBoxAndCount051BBB41 70:BB41
; WHAT IT DOES: Loads the record; a count of $40 and the hit box offset -4, $20.
; HOW: LoadObjectRecord and stores.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
LoadWithBoxAndCount051BBB41:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$40
    sta OBJ_WORK_D,x
    lda #$FC
    sta OBJ_HITBOX_DX,x
    lda #$20
    sta OBJ_HITBOX_DY,x
    rts

; @original FollowTwoBelowAndStep051B 70:BB54
; WHAT IT DOES: Takes the place of the object two slots down and steps the list at $BB67.
; HOW: CopyObjectPlaceBack and StepObjectFrames.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
FollowTwoBelowAndStep051B:
.a8
.i8
    txa
    tay
    dey
    dey
    CALL VecCopyObjectPlaceBack
    SETLIST List_BB67
    CALL VecStepObjectFrames
    rts

; @original RiseAndExpire051B 70:BB78
; WHAT IT DOES: No hit box; moves by $BB91, draws with attribute bit 4 and clears the object when its count runs out.
; HOW: A call and a countdown of OBJ_WORK_D.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
RiseAndExpire051B:
.a8
.i8
    stz OBJ_HITBOX_ON,x
    jsr WaterLevelByDistance051B
    lda OBJ_SPRITE_ATTR,x
    ora #$10
    sta OBJ_SPRITE_ATTR,x
    dec OBJ_WORK_D,x
    bne RiseAndExpire051B_at0
    JUMP VecClearObject
RiseAndExpire051B_at0:
    rts

; @original WaterLevelByDistance051B 70:BB91
; WHAT IT DOES: Sets the water level from the table at $BBB1, by the player's distance and the count in OBJ_WORK_J.
; HOW: A word table indexed by distance / 4 in steps of 16, plus the count's low bits doubled.
; Entry: X the object. Exit: X kept; RiseAndExpire051B reads no register after it.
WaterLevelByDistance051B:
.a8
.i8
    lda OBJ_WORK_J,x
    and #$07
    asl a
    sta <zTemp00
    CALL VecDistanceXToPlayer
    lsr a
    lsr a
    and #$F0
    clc
    adc <zTemp00
    tay
    lda WaterLevelByDistance051BLevels,y
    sta RasterWaterWanted
    lda WaterLevelByDistance051BLevels+1,y
    sta LevelYHi
    rts

; @original ByState051BBBF1 70:BBF1
; WHAT IT DOES: Goes to the state's handler.
; HOW: A table of handlers (ByState051BBBF1States) by the state doubled.
; Entry: X the object. Exit: as the handler leaves them.
ByState051BBBF1:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    lda ByState051BBBF1States,y
    sta <zTemp00
    lda ByState051BBBF1States+1,y
    sta <zTemp01
    jmp (zTemp00)

; @original LaunchByStartArgAngle051B 70:BC09
; WHAT IT DOES: Loads the record, moves one step by speed high bytes $F4, $DA, then sets the velocity from the angle the
; table at $BC2B holds for OBJ_START_ARG, magnitude $0200.
; HOW: ApplyVelocity and SetVelocityFromAngle; the speeds' high bytes by X doubled.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
LaunchByStartArgAngle051B:
.a8
.i8
    CALL VecLoadObjectRecord
    phx
    txa
    asl a
    tax
    lda #$F4
    sta OBJ_VX+1,x
    lda #$DA
    sta OBJ_VY+1,x
    plx
    CALL VecApplyVelocity
    lda #$00
    sta <zTemp00
    lda #$02
    sta <zTemp01
    ldy OBJ_START_ARG,x
    lda LaunchByStartArgAngle051BAngles,y
    CALL VecSetVelocityFromAngle
    rts

; @original FlyUntilTerrain051B 70:BC2E
; WHAT IT DOES: Steps the list at $BC6C and moves; on terrain stops the sideways move, rises at -1 and goes to the next
; state as sprite set 3.
; HOW: ProbeTerrain request $2B with SpriteFlipMask 8; the speeds zeroed and set -1.0 by 16-bit stores (A, N, Z dead: A loaded next).
; Entry: X the object, Y as the dispatch left it (the probe's column when the frame list does not step). Exit: X kept;
; no caller reads more (it ends an object's handler).
FlyUntilTerrain051B:
.a8
.i8
    SETLIST List_BC6C
    CALL VecStepObjectFrames
    CALL VecApplyVelocity
    lda #$08
    sta <SpriteFlipMask
    lda #$2B
    CALL VecProbeTerrain
    and #$03
    beq FlyUntilTerrain051B_at0
    stz OBJ_HITBOX_ON,x
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    stz OBJ_VX,x
    lda #$FF00
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    lda #$03
    sta OBJ_SPRITE_SET,x
    stz OBJ_FRAME,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_STATE,x
FlyUntilTerrain051B_at0:
    rts

; @original StepThenClear051BBC75 70:BC75
; WHAT IT DOES: Steps the list at $BC86 and clears the object when it ends.
; HOW: StepObjectFrames, ClearObject.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
StepThenClear051BBC75:
.a8
.i8
    SETLIST List_BC86
    CALL VecStepObjectFrames
    bne StepThenClear051BBC75_at0
    JUMP VecClearObject
StepThenClear051BBC75_at0:
    rts

; @original SpawnWhileSlot16Absent051B 70:BC95
; WHAT IT DOES: State 0 loads the record. Then, unless the object in slot $10 is kind $24, counts the 16-bit wait in
; OBJ_PIECE_NEXT:PIECE_PLACE down and at zero starts a kind $46 object in a free slot from $30, waiting $C0 again.
; HOW: A 16-bit decrement and FindFreeSlotFrom30.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
SpawnWhileSlot16Absent051B:
.a8
.i8
    lda OBJ_STATE,x
    bne SpawnWhileSlot16Absent051B_at0
    JUMP VecLoadObjectRecord
SpawnWhileSlot16Absent051B_at0:
    lda OBJ_KIND+16
    cmp #$24
    beq SpawnWhileSlot16Absent051B_at2
    lda OBJ_WORK_E,x
    ora OBJ_WORK_D,x
    beq SpawnWhileSlot16Absent051B_at1
    lda OBJ_WORK_E,x
    sec
    sbc #$01
    sta OBJ_WORK_E,x
    lda OBJ_WORK_D,x
    sbc #$00
    sta OBJ_WORK_D,x
    rts
SpawnWhileSlot16Absent051B_at1:
    CALL VecFindFreeSlotFrom30
    bcc SpawnWhileSlot16Absent051B_at2
    lda #$46
    CALL VecStartObjectAtPlace
    stz OBJ_WORK_D,x
    lda #$C0
    sta OBJ_WORK_E,x
SpawnWhileSlot16Absent051B_at2:
    rts

; @original StepThenByState051BBCD9 70:BCD9
; WHAT IT DOES: Steps the list at $BCFE ($BCF2) and goes to the state's handler.
; HOW: A table of handlers (StepThenByState051BBCD9States) by the state doubled.
; Entry: X the object. Exit: as the handler leaves them.
StepThenByState051BBCD9:
.a8
.i8
    jsr StepListBCFE051B
    lda OBJ_STATE,x
    asl a
    tay
    lda StepThenByState051BBCD9States,y
    sta <zTemp00
    lda StepThenByState051BBCD9States+1,y
    sta <zTemp01
    jmp (zTemp00)

; @original StepListBCFE051B 70:BCF2
; WHAT IT DOES: Steps the list at $BCFE.
; HOW: StepObjectFrames.
; Entry: X the object. Exit: X kept; StepThenByState051BBCD9 reads no register after it.
StepListBCFE051B:
.a8
.i8
    SETLIST List_BCFE
    CALL VecStepObjectFrames
    rts

; @original ScrollShortOfRightEnd051B 70:BD07
; WHAT IT DOES: Carry set when the camera is two screens or more short of the right end, or one short with its low byte
; under $E0; clear otherwise.
; HOW: ScrollXMaxHi less ScrollXHiScreen, and the camera's X low byte (the first element of ScrollX).
; Entry: nothing. Exit: true (C set) when the camera is two screens or more short of the right end, or one short with
; its low byte under $E0; A the difference or ScrollX's low byte, N and Z from its compare.
ScrollShortOfRightEnd051B:
.a8
.i8
    lda ScrollXMaxHi
    sec
    sbc ScrollXHiScreen
    cmp #$02
    bcs ScrollShortOfRightEnd051B_at0
    cmp #$00
    beq ScrollShortOfRightEnd051B_at1
    lda ScrollX
    cmp #$E0
    bcs ScrollShortOfRightEnd051B_at1
    sec
ScrollShortOfRightEnd051B_at0:
    rts
ScrollShortOfRightEnd051B_at1:
    clc
    rts

; @original EnterFromEdgeBySide051B 70:BD21
; WHAT IT DOES: Loads the record and places the object at X $FFE0 with X speed $0140 and OBJ_FACING_LEFT 1, or at X
; $0120 with speed $FEC0: the former when the player's X low is $C0 or more, or between $40 and $C0 with the camera near
; its right end or the player facing left. Y is the player's less $10.
; HOW: The player's X low and facing; ScrollShortOfRightEnd051B. The place, speed and Y words are 16-bit (X doubled); the player's X low byte is compared as a byte; the subtract's A, N, Z are dead (rts, no caller reads more).
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
EnterFromEdgeBySide051B:
.a8
.i8
    CALL VecLoadObjectRecord
    lda OBJ_X
    cmp #$40
    bcc EnterFromEdgeBySide051B_at1
    cmp #$C0
    bcs EnterFromEdgeBySide051B_at0
    jsr ScrollShortOfRightEnd051B
    bcc EnterFromEdgeBySide051B_at0
    lda OBJ_FACING_LEFT
    beq EnterFromEdgeBySide051B_at1
EnterFromEdgeBySide051B_at0:
    lda #$01
    sta OBJ_FACING_LEFT,x
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda #$FFE0
    sta OBJ_X,x
    lda #$0140
    sta OBJ_VX,x
    sep #$20
    .a8
    plx
    bra EnterFromEdgeBySide051B_at2
EnterFromEdgeBySide051B_at1:
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda #$0120
    sta OBJ_X,x
    lda #$FEC0
    sta OBJ_VX,x
    sep #$20
    .a8
    plx
EnterFromEdgeBySide051B_at2:
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda OBJ_Y
    sec
    sbc #$0010
    sta OBJ_Y,x
    sep #$20
    .a8
    plx
    rts

; @original BobOnCosine051B 70:BD79
; WHAT IT DOES: Y speed from the cosine of OBJ_WORK_D, magnitude 1.0; moves, and advances the angle by 2.
; HOW: ScaleByCosine and ApplyVelocity; the speed is one 16-bit load of the product word (SpriteFlipMask, zPlaneRowsLeft: $14-$15) stored to OBJ_VY by X doubled; its A, N, Z are dead (a call follows).
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
BobOnCosine051B:
.a8
.i8
    lda #$00
    sta <zTemp00
    lda #$01
    sta <zTemp01
    lda OBJ_WORK_D,x
    CALL VecScaleByCosine
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda <SpriteFlipMask
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    CALL VecApplyVelocity
    lda OBJ_WORK_D,x
    clc
    adc #$02
    sta OBJ_WORK_D,x
    rts

; @original CountHitThenByState051BBD9E 70:BD9E
; WHAT IT DOES: Counts OBJ_WORK_D up, checks for a hit ($BDCE) and goes to the state's handler.
; HOW: A table of handlers (CountHitThenByState051BBD9EStates) by the state doubled.
; Entry: X the object. Exit: as the handler leaves them.
CountHitThenByState051BBD9E:
.a8
.i8
    inc OBJ_WORK_D,x
    jsr State11WhenHit051BBDCE
    lda OBJ_STATE,x
    asl a
    tay
    lda CountHitThenByState051BBD9EStates,y
    sta <zTemp00
    lda CountHitThenByState051BBD9EStates+1,y
    sta <zTemp01
    jmp (zTemp00)

; @original State11WhenHit051BBDCE 70:BDCE
; WHAT IT DOES: Under state $0B, a hit (OBJ_HIT_STATUS bit 7) goes to state $0B, substate 0.
; HOW: Two tests.
; Entry: X the object. Exit: X kept; CountHitThenByState051BBD9E reads no register after it.
State11WhenHit051BBDCE:
.a8
.i8
    lda OBJ_STATE,x
    cmp #$0B
    bcs State11WhenHit051BBDCE_at0
    lda OBJ_HIT_STATUS,x
    and #$80
    beq State11WhenHit051BBDCE_at0
    lda #$0B
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
State11WhenHit051BBDCE_at0:
    rts
