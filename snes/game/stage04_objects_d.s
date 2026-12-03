; Stage 4's (the overlay of sectors 07DA-07E0) object handlers: asm/rondo/object/stage04_objects_d.s converted for the SA-1. Conventions: snes/game/CONVENTIONS.md.
; The overlay's tables are read from the disc as `@disc` tables local to this file (the image after the stage's load);
; handler words of dispatch tables are the routines' names, the frame lists the routines hand to StepObjectFrames in
; zTemp10-11 are the lists' own labels (a native address in this bank; StepObjectFrames reads them through the caller's
; data bank). The words of an object (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY) are reached through a doubled slot register put
; round the instructions that touch them (SLOT2*/YKEEP/XKEEP: A, X, Y and every flag come back as they were).

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"

.export SwingAroundNextAndSound07DD, CountHitsThenByState07DD, HurtTimeByHit07DD
.export DropWithoutBase07DD, TailByBodyState07DD, NextStateAfterWait30_07DD
.export BurningWaterAtCounts07DD, ThrowEmberOfRow07DD, SpawnWhenSlotsFree07DD
.export FindEmptyOf30to34_07DD, ByState07DAC45D, EnterFromRandomSide07DD
.export WalkOnLanding07DD, WalkUntilNearSlot4D07DD

.segment "CODE"
.a8
.i8

; @disc load stage 4
; @disc bytes SwingAroundNextAndSound07DAList 71:C21A 5
; @disc code CountHitsThenByState07DAStates 71:C2C6 5 map=4000:69,6000:6A,8000:6B pick=40D2:VecLoadObjectRecord,C30C:TailByBodyState07DD,C36B:NextStateAfterWait30_07DD,C379:BurningWaterAtCounts07DD,C0A6:NothingState07DD
; @disc bytes HurtTimeByHit07DATimes 70:A27D 16
; @disc bytes TailByBodyState07DABobs 71:C360 2
; @disc bytes TailByBodyState07DASpeeds 71:C362 4
; @disc bytes TailByBodyState07DAList 71:C366 5
; @disc bytes BurningWaterAtCounts07DAList 71:C3B4 13
; @disc bytes BurningWaterAtCounts07DALevels 71:C3C1 16
; @disc bytes BurningWaterAtCounts07DATimes 71:C3F5 8
; @disc bytes ThrowEmberOfRow07DASpeeds 71:C3FD 16
; @disc bytes SpawnWhenSlotsFree07DAWaits 71:C445 8
; @disc code ByState07DAC45DStates 71:C46F 4 map=4000:69,6000:6A,8000:6B pick=C477:EnterFromRandomSide07DD,C4CE:WalkOnLanding07DD,C4EE:WalkUntilNearSlot4D07DD,C552:SparkOnFirstScreen07DD
; @disc bytes EnterFromRandomSide07DAPlaces 71:C4C6 8
; @disc bytes WalkOnLanding07DASpeeds 71:C4EA 4
; @disc ptrs WalkUntilNearSlot4D07DALists 71:C544 2
; @disc bytes List_C548 71:C548 5
; @disc bytes List_C54D 71:C54D 5

.macro SLOT2XK
    phx
    php
    pha
    txa
    asl a
    tax
    pla
    plp
.endmacro
.macro SLOT2XF
    phx
    php
    txa
    asl a
    tax
    plp
.endmacro
.macro SLOT2YK
    phx
    php
    pha
    tya
    asl a
    tax
    pla
    plp
.endmacro

; @original SwingAroundNextAndSound07DD 71:C25F
; WHAT IT DOES: Steps the list at $C21A and circles the object in the next slot, its height halved; each full turn sounds $4A and
; goes back a state.
; HOW: CopyObjectPlaceBack, ApplyVelocityY $23, SetVelocityFromAngle magnitude $1000. 16-bit runs (rep #$20 / sep #$20): zTemp10, zTemp00, OBJ_VY.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
SwingAroundNextAndSound07DD:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(SwingAroundNextAndSound07DAList)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    txa
    tay
    iny
    CALL VecCopyObjectPlaceBack
    SLOT2F
    lda #$23
    sta OBJ_VY+1,y
    YKEEP
    CALL VecApplyVelocityY
    rep #$20
    .a16
    lda #$1000
    sta <zTemp00
    sep #$20
    .a8
    lda OBJ_PIECE_NEXT,x
    CALL VecSetVelocityFromAngle
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda OBJ_VY,x
    cmp #$8000                  ; C the sign: the arithmetic shift right of the word
    ror OBJ_VY,x
    sep #$20
    .a8
    plx
    CALL VecApplyVelocity
    lda OBJ_PIECE_NEXT,x
    clc
    adc #$08
    sta OBJ_PIECE_NEXT,x
    bcc SwingAroundNextAndSound07DD_at0
    lda #$4A
    CALL VecSoundCommand
    dec OBJ_STATE,x
SwingAroundNextAndSound07DD_at0:
    rts

; @original CountHitsThenByState07DD 71:C2AB
; WHAT IT DOES: Counts, takes the hurt time ($C2D0), drops without the arm ($C2E2) and goes to the state's handler.
; HOW: A table of handlers at $C2C6. 16-bit runs (rep #$20 / sep #$20): zTemp00.
; Entry: X the object. Exit: as the handler leaves them.
CountHitsThenByState07DD:
    .a8
    .i8
    inc OBJ_PIECE_NEXT,x
    jsr HurtTimeByHit07DD
    jsr DropWithoutBase07DD
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda CountHitsThenByState07DAStates,y
    sta <zTemp00
    sep #$20
    .a8
    xba                         ; A the high byte, N and Z from it, as the original left them
    jmp (zTemp00)

; @original HurtTimeByHit07DD 71:C2D0
; WHAT IT DOES: Sets the hurt time the table gives for a hit's type and $18 frames of invulnerability.
; HOW: OBJ_HIT_TAKEN indexes the table.
; Entry: X the object. Exit: X kept; CountHitsThenByState07DD reads no register after it.
HurtTimeByHit07DD:
    .a8
    .i8
    lda OBJ_HIT_TAKEN,x
    beq HurtTimeByHit07DD_at0
    tay
    lda HurtTimeByHit07DATimes,y
    sta OBJ_HURT_TIMER,x
    lda #$18
    sta OBJ_INVULN_TIMER,x
HurtTimeByHit07DD_at0:
    rts

; @original DropWithoutBase07DD 71:C2E2
; WHAT IT DOES: Under state 2, once the slot below no longer holds kind $AB, goes to state 2 with pace bits 3-6 cleared, the
; animation restarted, no hit box and a wait of $30.
; HOW: The kind of slot X-1.
; Entry: X the object. Exit: X kept; CountHitsThenByState07DD reads no register after it.
DropWithoutBase07DD:
    .a8
    .i8
    lda OBJ_STATE,x
    cmp #$02
    bcs DropWithoutBase07DD_at0
    lda OBJ_KIND-1,x
    cmp #$AB
    beq DropWithoutBase07DD_at0
    lda #$02
    sta OBJ_STATE,x
    lda OBJ_PACE,x
    and #$87
    sta OBJ_PACE,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    stz OBJ_HITBOX_ON,x
    lda #$30
    sta OBJ_PIECE_PLACE,x
DropWithoutBase07DD_at0:
    rts

; @original TailByBodyState07DD 71:C30C
; WHAT IT DOES: Steps the list at $C366; frame $59 unless the body two slots below is alive. While the slot below is in state 1,
; bobs and drifts by screen side; else sits at Y $8E.
; HOW: Reads of slots X-2 and X-1. 16-bit runs (rep #$20 / sep #$20): zTemp10, OBJ_VX.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
TailByBodyState07DD:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(TailByBodyState07DAList)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    lda OBJ_KIND-2,x
    cmp #$AA
    bne TailByBodyState07DD_at0
    lda OBJ_STATE-2,x
    cmp #$02
    bcc TailByBodyState07DD_at1
TailByBodyState07DD_at0:
    lda #$59
    sta OBJ_FRAME,x
TailByBodyState07DD_at1:
    lda OBJ_STATE-1,x
    cmp #$01
    bne TailByBodyState07DD_at2
    lda OBJ_PIECE_NEXT,x
    lsr a
    lsr a
    and #$01
    tay
    SLOT2XF
    lda OBJ_Y,x
    clc
    adc TailByBodyState07DABobs,y
    sta OBJ_Y,x
    lda OBJ_X+1,x
    and #$01
    asl a
    tay
    rep #$20
    .a16
    lda TailByBodyState07DASpeeds,y
    sta OBJ_VX,x
    sep #$20
    .a8
    XKEEP
    CALL VecApplyVelocityX
    rts
TailByBodyState07DD_at2:
    SLOT2F
    lda #$8E
    sta OBJ_Y,y
    YKEEP
    rts

; @original NextStateAfterWait30_07DD 71:C36B
; WHAT IT DOES: Counts OBJ_PIECE_PLACE out, reloads $30 and goes on.
; HOW: A countdown.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
NextStateAfterWait30_07DD:
    .a8
    .i8
    dec OBJ_PIECE_PLACE,x
    bne NextStateAfterWait30_07DD_at0
    lda #$30
    sta OBJ_PIECE_PLACE,x
    inc OBJ_STATE,x
NextStateAfterWait30_07DD_at0:
    rts

; @original BurningWaterAtCounts07DD 71:C379
; @stop C3B4
; WHAT IT DOES: Steps the list at $C3B4; at its end clears the water level and the object. Meanwhile flickers the water level,
; counts down, and at eight counts throws embers ($C3D1).
; HOW: A search of the counts. 16-bit runs (rep #$20 / sep #$20): zTemp10.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler). At a count in its table it
; goes on into ThrowEmberOfRow07DD with Y the row.
BurningWaterAtCounts07DD:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(BurningWaterAtCounts07DAList)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne BurningWaterAtCounts07DD_at0
    stz RasterWaterWanted
    stz LevelYHi
    JUMP VecClearObject
BurningWaterAtCounts07DD_at0:
    lda OBJ_PIECE_PLACE,x
    and #$07
    asl a
    tay
    lda BurningWaterAtCounts07DALevels,y
    sta RasterWaterWanted
    lda BurningWaterAtCounts07DALevels+1,y
    sta LevelYHi
    dec OBJ_PIECE_PLACE,x
    ldy #$00
BurningWaterAtCounts07DD_at1:
    lda OBJ_PIECE_PLACE,x
    cmp BurningWaterAtCounts07DATimes,y
    beq ThrowEmberOfRow07DD
    iny
    cpy #$08
    bcc BurningWaterAtCounts07DD_at1
    rts

; @original ThrowEmberOfRow07DD 71:C3D1
; WHAT IT DOES: Starts a kind $9E ember with the speed pair Y picks and moves it.
; HOW: The row doubled kept in zBurstCount.
; Entry: X the object, Y the row of the count that matched. Exit: X kept (pushed and pulled); no caller reads more (it
; ends an object's handler).
ThrowEmberOfRow07DD:
    .a8
    .i8
    tya
    asl a
    sta <zBurstCount
    CALL VecFindFreeSlotFrom30
    bcc ThrowEmberOfRow07DD_at0
    lda #$9E
    CALL VecStartObjectAtPlace
    phx
    ldx <zBurstCount
    lda ThrowEmberOfRow07DASpeeds,x
    SLOT2YK
    sta OBJ_VX+1,x
    XKEEP
    lda ThrowEmberOfRow07DASpeeds+1,x
    SLOT2YK
    sta OBJ_VY+1,x
    XKEEP
    plx
    SXY_KEEP
    CALL VecApplyVelocity
    SXY_KEEP
ThrowEmberOfRow07DD_at0:
    rts

; @original SpawnWhenSlotsFree07DD 71:C40D
; WHAT IT DOES: Counts OBJ_WORK_D out, then, a slot of $30-$34 free, starts a kind $29 object there with this argument and picks
; the next wait from the table.
; HOW: FindEmptyOf30to34_07DD and NextRandom.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
SpawnWhenSlotsFree07DD:
    .a8
    .i8
    lda OBJ_STATE,x
    bne SpawnWhenSlotsFree07DD_at0
    JUMP VecLoadObjectRecord
SpawnWhenSlotsFree07DD_at0:
    lda OBJ_PIECE_NEXT,x
    beq SpawnWhenSlotsFree07DD_at1
    dec OBJ_PIECE_NEXT,x
    rts
SpawnWhenSlotsFree07DD_at1:
    jsr FindEmptyOf30to34_07DD
    bcc SpawnWhenSlotsFree07DD_at2
    CALL VecClearObjectInY
    lda #$29
    CALL VecStartObjectAtPlace
    lda OBJ_START_ARG,x
    sta OBJ_START_ARG,y
    asl a
    asl a
    sta <zTemp00
    CALL VecNextRandom
    and #$03
    clc
    adc <zTemp00
    tay
    lda SpawnWhenSlotsFree07DAWaits,y
    sta OBJ_PIECE_NEXT,x
SpawnWhenSlotsFree07DD_at2:
    rts

; @original FindEmptyOf30to34_07DD 71:C44D
; WHAT IT DOES: Y the first of slots $30-$34 holding no object, carry set; carry clear when none is.
; HOW: A walk of the kinds.
; Entry: nothing. Exit: true (C set) with Y the first empty slot of $30 to $34; else C clear, Y $35.
FindEmptyOf30to34_07DD:
    .a8
    .i8
    ldy #$30
FindEmptyOf30to34_07DD_at0:
    lda OBJ_KIND,y
    beq FindEmptyOf30to34_07DD_at1
    iny
    cpy #$35
    bcc FindEmptyOf30to34_07DD_at0
    clc
    rts
FindEmptyOf30to34_07DD_at1:
    sec
    rts

; @original ByState07DAC45D 71:C45D
; WHAT IT DOES: Goes to the state's handler.
; HOW: A table of handlers at $C46F. 16-bit runs (rep #$20 / sep #$20): zTemp00.
; Entry: X the object. Exit: as the handler leaves them.
ByState07DAC45D:
    .a8
    .i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda ByState07DAC45DStates,y
    sta <zTemp00
    sep #$20
    .a8
    xba                         ; A the high byte, N and Z from it, as the original left them
    jmp (zTemp00)

; @original EnterFromRandomSide07DD 71:C477
; WHAT IT DOES: Loads the record; number 0 faces right, others at random, but half the time not at all while one of slots $14,
; $1C or $24 holds kind $35 (then cleared). Takes the X for number and facing.
; HOW: NextRandom and the kinds of three slots. 16-bit runs (rep #$20 / sep #$20): OBJ_X.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
EnterFromRandomSide07DD:
    .a8
    .i8
    CALL VecLoadObjectRecord
    lda #$00
    lda OBJ_START_ARG,x
    beq EnterFromRandomSide07DD_at3
    CALL VecNextRandom
    and #$01
    beq EnterFromRandomSide07DD_at2
    lda OBJ_KIND+20
    cmp #$35
    bne EnterFromRandomSide07DD_at0
    JUMP VecClearObject
EnterFromRandomSide07DD_at0:
    lda OBJ_KIND+28
    cmp #$35
    bne EnterFromRandomSide07DD_at1
    JUMP VecClearObject
EnterFromRandomSide07DD_at1:
    lda OBJ_KIND+36
    cmp #$35
    bne EnterFromRandomSide07DD_at2
    JUMP VecClearObject
EnterFromRandomSide07DD_at2:
    CALL VecNextRandom
    and #$01
EnterFromRandomSide07DD_at3:
    sta OBJ_FACING_LEFT,x
    asl a
    sta <zTemp00
    lda OBJ_START_ARG,x
    asl a
    asl a
    clc
    adc <zTemp00
    tay
    SLOT2XF
    rep #$20
    .a16
    lda EnterFromRandomSide07DAPlaces,y
    sta OBJ_X,x
    sep #$20
    .a8
    XKEEP
    rts

; @original WalkOnLanding07DD 71:C4CE
; WHAT IT DOES: On landing, takes the walking speed for the facing and goes on.
; HOW: StopOnLanding with height $0C. 16-bit runs (rep #$20 / sep #$20): OBJ_VX.
; Entry: X the object; Y and C as the dispatch left them (StopOnLanding's column and carry). Exit: X kept; no caller
; reads more (it ends an object's handler).
WalkOnLanding07DD:
    .a8
    .i8
    lda #$0C
    CALL VecStopOnLanding
    bcc WalkOnLanding07DD_at0
    lda OBJ_FACING_LEFT,x
    asl a
    tay
    SLOT2XF
    rep #$20
    .a16
    lda WalkOnLanding07DASpeeds,y
    sta OBJ_VX,x
    sep #$20
    .a8
    XKEEP
    inc OBJ_STATE,x
WalkOnLanding07DD_at0:
    rts

; @original WalkUntilNearSlot4D07DD 71:C4EE
; WHAT IT DOES: Within $60 of the object in slot $4D becomes kind $9C with sound $8E. Else steps the list for its argument,
; moves and lands: a wall sends it to state 3, off the ground to state 1.
; HOW: RightOfObject4DWithin, MoveAndLand with height $0C. 16-bit runs (rep #$20 / sep #$20): zTemp10, OBJ_VX.
; Entry: X the object, Y as the dispatch left it (the sound's Y). Exit: X kept; no caller reads more (it ends an
; object's handler).
WalkUntilNearSlot4D07DD:
    .a8
    .i8
    lda #$60
    CALL RightOfObject4DWithin
    bcc WalkUntilNearSlot4D07DD_at0
    lda #$8E
    CALL VecSoundCommand
    lda #$9C
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    rts
WalkUntilNearSlot4D07DD_at0:
    lda OBJ_START_ARG,x
    asl a
    tay
    rep #$20
    .a16
    lda WalkUntilNearSlot4D07DALists,y
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    lda #$0C
    CALL VecMoveAndLand
    bcs WalkUntilNearSlot4D07DD_at2
    and #$01
    bne WalkUntilNearSlot4D07DD_at1
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    SLOT2XK
    rep #$20
    .a16
    stz OBJ_VX,x
    sep #$20
    .a8
    XKEEP
    lda #$01
    sta OBJ_STATE,x
WalkUntilNearSlot4D07DD_at1:
    rts
WalkUntilNearSlot4D07DD_at2:
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    stz OBJ_HITBOX_ON,x
    stz OBJ_SUBSTATE,x
    lda #$03
    sta OBJ_STATE,x
    rts
