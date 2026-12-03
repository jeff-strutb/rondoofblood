; stage05_objects_c: asm/rondo/object/stage05_objects_c.s converted for the SA-1 (every routine of the original).
; Conventions: snes/game/CONVENTIONS.md and snes/game/player_input.s's head. Frame lists and tables the routines read are the
; overlay's own bytes, read from the disc at build time by the `; @disc` lines below (the lists are the pointers StepObjectFrames takes).

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"

.export LoadPaleEnemy093E, WakeWhenNear093E, StepThenNext093E, ChooseByDistance093E, PickWaitThenMove093E
.export StepWaiting093E, CountToTurn093E, AimNearPlayer093E, CurveSlowing093E, DriftToPlayer093E
.export DriftUntilWait093E, DriftByHeight093E, BySubstate093ECADF, ChooseAttack093E, DashByFacing093E
.export DashThenAim093E, FlyThenState4_093E, AimBesidePlayer093E, FlyAtPoint093E, ThrowAtFrame6C_093E
.export RestartState3_093E, AimAtPoint50_093E, FlyUntilEdge093E, SpitAtFrame6C_093E, StartSevenFlames093E
.export BySubstate093ECD6B, LungeFromHolder093E, LungeAway093E, CountThenState3_093E, DieWithSparks093E
.export FlameBurst093E, LaunchFlame093E, FlyFlame093E, HeadChecksThenBody093E, ByState093ECFAB
.export FacePlayerInSomeStates093E, State5WhenHit093E, SetHitBoxByFrame093F, DriveBodyBelow093F

.segment "CODE"
.a8
.i8

; @disc load stage 5
; @disc bytes StepThenNext093EList 71:C92A 16
; @disc bytes ChooseByDistance093ERows 71:C967 16
; @disc bytes ChooseByDistance093EStates 71:C977 2
; @disc bytes PickWaitThenMove093EWaits 71:C994 4
; @disc bytes StepWaiting093EList 71:C9CE 8
; @disc bytes CountToTurn093ECounts 71:C9D5 4
; @disc bytes AimNearPlayer093EOffsets 71:CA09 8
; @disc bytes AimNearPlayer093EWaits 71:CA11 8
; @disc bytes CurveSlowing093EList 71:CA53 8
; @disc bytes DriftByHeight093ESpeeds 71:CAA7 4
; @disc code BySubstate093ECADFHandlers 71:CAF1 10 pick=CB05:ChooseAttack093E,CB3C:DashByFacing093E,CB55:DashThenAim093E,CBA5:FlyThenState4_093E,CBD6:AimBesidePlayer093E,CC06:FlyAtPoint093E,CC44:ThrowAtFrame6C_093E,CC99:AimAtPoint50_093E,CCBF:FlyUntilEdge093E,CCFD:SpitAtFrame6C_093E
; @disc bytes DashByFacing093ESpeeds 71:CB51 4
; @disc bytes DashThenAim093EList 71:CB8C 26
; @disc bytes FlyThenState4_093EList 71:CBC7 16
; @disc bytes AimBesidePlayer093EOffsets 71:CC02 4
; @disc bytes FlyAtPoint093EList 71:CC3D 8
; @disc bytes ThrowAtFrame6C_093EList 71:CC7A 32
; @disc bytes AimAtPoint50_093EXs 71:CCBD 2
; @disc bytes FlyUntilEdge093EList 71:CCE4 26
; @disc bytes SpitAtFrame6C_093EList 71:CD25 32
; @disc code BySubstate093ECD6BHandlers 71:CD7D 3 pick=CD83:LungeFromHolder093E,CDD7:LungeAway093E,CE02:CountThenState3_093E
; @disc bytes LungeFromHolder093EOffsets 71:CDD5 2
; @disc bytes LungeAway093EList 71:CDF3 16
; @disc bytes DieWithSparks093ETimes 71:CE68 8
; @disc bytes FlameBurst093EList 71:CED6 24
; @disc bytes LaunchFlame093ESpeeds 71:CF1D 2
; @disc bytes LaunchFlame093EAngles 71:CF1F 2
; @disc bytes LaunchFlame093ESpread 71:CF21 7
; @disc bytes FlyFlame093EList 71:CF41 10
; @disc bytes FlameBurst093EBoxes 71:CF81 24
; @disc code ByState093ECFABHandlers 71:CFBD 6 pick=D083:SetUpRidersAround093F,D0AA:NextOnFirstScreen093F,D0B3:WalkLeftUntilMap720_093F,D156:WalkRightUntilMap8A0_093F,D184:BySubstate093FD184,D344:BySubstate093FD344
; @disc bytes FacePlayerInSomeStates093EFaced 71:CFDA 16
; @disc bytes DriveBodyBelow093FSpeeds 71:D56F 74
; @disc bytes SetHitBoxByFrame093FBoxes 71:D605 140
DriftToPlayer093ESpeeds = DriftByHeight093ESpeeds

; @original LoadPaleEnemy093E 71:C8EB
; WHAT IT DOES: Loads the record with attribute $8D.
; HOW: LoadObjectRecord.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
LoadPaleEnemy093E:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$8D
    sta OBJ_SPRITE_ATTR,x
    rts

; @original WakeWhenNear093E 71:C8F4
; WHAT IT DOES: Argument 0: within $74 of the player, drops the attribute, sets loop flags $60 and a hit box, and goes on.
; HOW: DistanceXToPlayer.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
WakeWhenNear093E:
.a8
.i8
    lda OBJ_START_ARG,x
    bne @at0
    CALL VecDistanceXToPlayer
    cmp #$74
    bcs @at0
    stz OBJ_SPRITE_ATTR,x
    lda OBJ_LOOP_FLAGS,x
    ora #$60
    sta OBJ_LOOP_FLAGS,x
    lda #$02
    sta OBJ_HITBOX_ON,x
    inc OBJ_STATE,x
@at0:
    rts

; @original StepThenNext093E 71:C914
; WHAT IT DOES: Steps the list at $C92A; at its end keeps $20 in OBJ_WORK_J and goes on.
; HOW: StepObjectFrames. The list pointer zTemp10-11 is one 16-bit store.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
StepThenNext093E:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(StepThenNext093EList)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    lda #$20
    sta OBJ_WORK_J,x
    inc OBJ_STATE,x
@at0:
    rts

; @original ChooseByDistance093E 71:C939
; WHAT IT DOES: Restarts the animation and substate. Far from the player, state 6; near, a random state from two tables.
; HOW: DistanceXToPlayer, DistanceYToPlayer, NextRandom.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
ChooseByDistance093E:
.a8
.i8
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    stz OBJ_SUBSTATE,x
    CALL VecDistanceXToPlayer
    cmp #$60
    bcs @at0
    CALL VecDistanceYToPlayer
    cmp #$60
    bcc @at1
@at0:
    lda #$06
    sta OBJ_STATE,x
    rts
@at1:
    CALL VecNextRandom
    and #$0F
    tay
    lda ChooseByDistance093ERows,y
    tay
    lda ChooseByDistance093EStates,y
    sta OBJ_STATE,x
    rts

; @original PickWaitThenMove093E 71:C979
; WHAT IT DOES: Substate 0 takes a random wait and restarts the animation; substate 1 moves ($C998).
; HOW: NextRandom and a table.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
PickWaitThenMove093E:
.a8
.i8
    lda OBJ_SUBSTATE,x
    bne StepWaiting093E
    CALL VecNextRandom
    and #$03
    tay
    lda PickWaitThenMove093EWaits,y
    sta OBJ_WORK_K,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_SUBSTATE,x
    rts

; @original StepWaiting093E 71:C998
; WHAT IT DOES: Steps the list at $C9CE, then counts ($C9A3).
; HOW: StepObjectFrames. The list pointer zTemp10-11 is one 16-bit store.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler). It runs on into
; CountToTurn093E.
StepWaiting093E:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(StepWaiting093EList)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames

; @original CountToTurn093E 71:C9A3
; WHAT IT DOES: Counts OBJ_WORK_K to state 3, else OBJ_WORK_J to state 7 with a new random count.
; HOW: Two countdowns.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
CountToTurn093E:
.a8
.i8
    dec OBJ_WORK_K,x
    bne @at0
    lda #$03
    sta OBJ_STATE,x
    rts
@at0:
    dec OBJ_WORK_J,x
    bne @at1
    CALL VecNextRandom
    and #$03
    tay
    lda CountToTurn093ECounts,y
    sta OBJ_WORK_J,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$07
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at1:
    rts

; @original AimNearPlayer093E 71:C9D9
; WHAT IT DOES: Substate 0 takes the angle to the player plus the row's offset, a wait, a turn of $0200 and counts the row on; substate 1 curves ($CA19).
; HOW: AngleToPlayer and tables.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
AimNearPlayer093E:
.a8
.i8
    lda OBJ_SUBSTATE,x
    bne CurveSlowing093E
    CALL VecAngleToPlayer
    sta OBJ_PIECE_PLACE,x
    lda OBJ_FALL_LO,x
    and #$07
    tay
    lda OBJ_PIECE_PLACE,x
    clc
    adc AimNearPlayer093EOffsets,y
    sta OBJ_PIECE_PLACE,x
    lda AimNearPlayer093EWaits,y
    sta OBJ_WORK_K,x
    lda #$02
    sta OBJ_SWOOP_SPEED_LO,x
    stz OBJ_SWOOP_SPEED_HI,x
    inc OBJ_FALL_LO,x
    inc OBJ_SUBSTATE,x
    rts

; @original CurveSlowing093E 71:CA19
; WHAT IT DOES: Steps the list at $CA53 and moves at the angle, slowing the speed by 8; then counts ($C9A3).
; HOW: SetVelocityFromAngle with the speed word. The list pointer zTemp10-11 is one 16-bit store.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler). It goes on to
; CountToTurn093E.
CurveSlowing093E:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(CurveSlowing093EList)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    lda OBJ_SWOOP_SPEED_HI,x
    sta <zTemp00
    lda OBJ_SWOOP_SPEED_LO,x
    sta <zTemp01
    lda OBJ_PIECE_PLACE,x
    CALL VecSetVelocityFromAngle
    CALL VecApplyVelocity
    lda OBJ_SWOOP_SPEED_LO,x
    ora OBJ_SWOOP_SPEED_HI,x
    beq @at0
    lda OBJ_SWOOP_SPEED_HI,x
    sec
    sbc #$08
    sta OBJ_SWOOP_SPEED_HI,x
    lda OBJ_SWOOP_SPEED_LO,x
    sbc #$00
    sta OBJ_SWOOP_SPEED_LO,x
@at0:
    jmp CountToTurn093E

; @original DriftToPlayer093E 71:CA5A
; WHAT IT DOES: Substate 0 stops, then drifts toward the player on each axis $60 or more away, with a wait of $20; substate 1 moves ($CAAB).
; HOW: Speed tables by side. OBJ_VX and OBJ_VY are 16-bit (the doubled slot in Y or X); speeds are word loads from the table.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
DriftToPlayer093E:
.a8
.i8
    lda OBJ_SUBSTATE,x
    beq @lb338
    jmp DriftUntilWait093E
@lb338:
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$0000
    sta OBJ_VX,y
    sta OBJ_VY,y
    sep #$20
    .a8
    CALL VecDistanceXToPlayer
    cmp #$60
    bcc @at0
    CALL VecSideOfPlayer
    and #$01
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda DriftToPlayer093ESpeeds,y
    sta OBJ_VX,x
    sep #$20
    .a8
    plx
@at0:
    CALL VecDistanceYToPlayer
    cmp #$60
    bcc @at1
    CALL VecSideOfPlayer
    and #$02
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda DriftToPlayer093ESpeeds,y
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
@at1:
    lda #$20
    sta OBJ_WORK_K,x
    inc OBJ_SUBSTATE,x
    rts

; @original DriftUntilWait093E 71:CAAB
; WHAT IT DOES: Steps the list at $CA53 and moves; the wait over, state 3.
; HOW: A countdown. The list pointer zTemp10-11 is one 16-bit store.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
DriftUntilWait093E:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(CurveSlowing093EList)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    CALL VecApplyVelocity
    dec OBJ_WORK_K,x
    bne @at0
    lda #$03
    sta OBJ_STATE,x
@at0:
    rts

; @original DriftByHeight093E 71:CAC4
; WHAT IT DOES: Takes the Y speed for being above or below the player, a wait of $20 and the next substate.
; HOW: SideOfPlayer bit 1. OBJ_VY is a 16-bit store of the table's speed word.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
DriftByHeight093E:
.a8
.i8
    CALL VecSideOfPlayer
    and #$02
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda DriftByHeight093ESpeeds,y
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    lda #$20
    sta OBJ_WORK_K,x
    inc OBJ_SUBSTATE,x
    rts

; @original BySubstate093ECADF 71:CADF
; WHAT IT DOES: Goes to the substate's handler.
; HOW: A table of handlers at $CAF1. The handler address is one 16-bit store into zTemp00; A (the high byte, N, Z) is reproduced with XBA.
; Entry: X the object. Exit: as the handler leaves them.
BySubstate093ECADF:
.a8
.i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
    .a16
    lda BySubstate093ECADFHandlers,y
    sta <zTemp00
    sep #$20
    .a8
    xba
    jmp (zTemp00)

; @original ChooseAttack093E 71:CB05
; WHAT IT DOES: One time in four substate 7; else level with the player substate 1, below it substate 4.
; HOW: NextRandom, DistanceYToPlayer, SideOfPlayer.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
ChooseAttack093E:
.a8
.i8
    CALL VecNextRandom
    and #$03
    bne @at1
@at0:
    lda #$07
    sta OBJ_SUBSTATE,x
    rts
@at1:
    CALL VecDistanceYToPlayer
    cmp #$18
    bcs @at2
    lda #$01
    sta OBJ_SUBSTATE,x
    rts
@at2:
    CALL VecSideOfPlayer
    and #$02
    beq @at0
    lda #$04
    sta OBJ_SUBSTATE,x
    rts

; @original DashByFacing093E 71:CB3C
; WHAT IT DOES: The X speed for the facing and the next substate.
; HOW: A table. OBJ_VX is a 16-bit store of the table's speed word.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
DashByFacing093E:
.a8
.i8
    lda OBJ_FACING_LEFT,x
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda DashByFacing093ESpeeds,y
    sta OBJ_VX,x
    sep #$20
    .a8
    plx
    inc OBJ_SUBSTATE,x
    rts

; @original DashThenAim093E 71:CB55
; WHAT IT DOES: Moves while the list at $CB8C steps; at its end aims at the player at speed $0300, faces them and goes on with a wait of $38.
; HOW: AngleToPlayer and SetVelocityFromAngle. The list pointer and the speed $0300 in zTemp00-01 are 16-bit stores.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
DashThenAim093E:
.a8
.i8
    CALL VecApplyVelocityX
    rep #$20
    .a16
    lda #.loword(DashThenAim093EList)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    CALL VecAngleToPlayer
    pha
    rep #$20
    .a16
    lda #$0300
    sta <zTemp00
    sep #$20
    .a8
    pla
    CALL VecSetVelocityFromAngle
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$38
    sta OBJ_WORK_K,x
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original FlyThenState4_093E 71:CBA5
; WHAT IT DOES: Steps the list at $CBC7 and moves; the wait over, state 4.
; HOW: A countdown. The list pointer zTemp10-11 is one 16-bit store.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
FlyThenState4_093E:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(FlyThenState4_093EList)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    CALL VecApplyVelocity
    dec OBJ_WORK_K,x
    bne @at0
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$04
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at0:
    rts

; @original AimBesidePlayer093E 71:CBD6
; WHAT IT DOES: Aims at a point beside the player at speed $0140, with a wait of $30.
; HOW: AngleToPlayerOffset. The point (zTemp08-0B) and the speed $0140 (zTemp00-01) are 16-bit.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
AimBesidePlayer093E:
.a8
.i8
    lda OBJ_FACING_LEFT,x
    asl a
    tay
    rep #$20
    .a16
    lda AimBesidePlayer093EOffsets,y
    sta <zTemp08
    stz <zTemp0A
    sep #$20
    .a8
    CALL VecAngleToPlayerOffset
    pha
    rep #$20
    .a16
    lda #$0140
    sta <zTemp00
    sep #$20
    .a8
    pla
    CALL VecSetVelocityFromAngle
    lda #$30
    sta OBJ_WORK_K,x
    inc OBJ_SUBSTATE,x
    rts

; @original FlyAtPoint093E 71:CC06
; WHAT IT DOES: Steps the list at $CC3D, moving and facing the player. The wait over, state 3 ($CC6B); below the player at $20-$2F down, next substate.
; HOW: DistanceYToPlayer. The list pointer zTemp10-11 is one 16-bit store.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
FlyAtPoint093E:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(FlyAtPoint093EList)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    CALL VecApplyVelocity
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
    dec OBJ_WORK_K,x
    beq RestartState3_093E
    CALL VecSideOfPlayer
    and #$02
    beq @at0
    CALL VecDistanceYToPlayer
    and #$F0
    cmp #$20
    bne @at0
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original ThrowAtFrame6C_093E 71:CC44
; WHAT IT DOES: Steps the list at $CC7A; at its end, or with no free slot, state 3 ($CC6B). At frame $6C starts a kind $2F object.
; HOW: FindFreeSlotFrom50. The list pointer zTemp10-11 is one 16-bit store.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
ThrowAtFrame6C_093E:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(ThrowAtFrame6C_093EList)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    beq RestartState3_093E
    bcc RestartState3_093E_at0
    lda OBJ_FRAME,x
    cmp #$6C
    bne RestartState3_093E_at0
    CALL VecFindFreeSlotFrom50
    bcc RestartState3_093E
    lda #$2F
    CALL VecStartObjectAtPlace
    lda OBJ_FACING_LEFT,x
    sta OBJ_FACING_LEFT,y
    rts

; @original RestartState3_093E 71:CC6B
; WHAT IT DOES: State 3 from its start.
; HOW: Stores.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
RestartState3_093E:
.a8
.i8
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$03
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
RestartState3_093E_at0:
    rts

; @original AimAtPoint50_093E 71:CC99
; WHAT IT DOES: Aims at the point the facing picks (Y $50) at speed $0140 and goes on.
; HOW: AngleToPoint. The point (zTemp08-0B) and the speed $0140 are 16-bit.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
AimAtPoint50_093E:
.a8
.i8
    ldy OBJ_FACING_LEFT,x
    rep #$20
    .a16
    lda AimAtPoint50_093EXs,y
    and #$00FF
    sta <zTemp08
    lda #$0050
    sta <zTemp0A
    sep #$20
    .a8
    CALL VecAngleToPoint
    pha
    rep #$20
    .a16
    lda #$0140
    sta <zTemp00
    sep #$20
    .a8
    pla
    CALL VecSetVelocityFromAngle
    inc OBJ_SUBSTATE,x
    rts

; @original FlyUntilEdge093E 71:CCBF
; WHAT IT DOES: Moves and steps the list at $CCE4; at its end or within $10 of a screen side, next substate.
; HOW: Compares of X low.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
FlyUntilEdge093E:
.a8
.i8
    CALL VecApplyVelocity
    rep #$20
    .a16
    lda #.loword(FlyUntilEdge093EList)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    beq @at0
    txa
    asl a
    tay
    lda OBJ_X,y
    cmp #$F0
    bcs @at0
    cmp #$10
    bcs @at1
@at0:
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_SUBSTATE,x
@at1:
    rts

; @original SpitAtFrame6C_093E 71:CCFD
; WHAT IT DOES: Steps the list at $CD25; at frame $6C starts the six flames ($CD44), at its end state 3.
; HOW: StepObjectFrames. The list pointer zTemp10-11 is one 16-bit store.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
SpitAtFrame6C_093E:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(SpitAtFrame6C_093EList)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    beq @at0
    bcc @at1
    lda OBJ_FRAME,x
    cmp #$6C
    bne @at1
    jmp StartSevenFlames093E
@at0:
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$03
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at1:
    rts

; @original StartSevenFlames093E 71:CD44
; WHAT IT DOES: Sound $25 and up to seven kind $36 flames in free slots, facing this way and numbered.
; HOW: FindFreeSlotFrom30 and StartObjectAtPlace.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler). Y at SoundCommand is passed
; as 0: it only pushes and pulls it back, and nothing reads it after (Jeff, 2026-11-28).
StartSevenFlames093E:
.a8
.i8
    lda #$25
    CALL VecSoundCommand
    lda #$07
    sta <zTemp00
    stz <zTemp01
@at0:
    CALL VecFindFreeSlotFrom30
    bcc @at1
    lda #$36
    CALL VecStartObjectAtPlace
    lda OBJ_FACING_LEFT,x
    sta OBJ_FACING_LEFT,y
    lda <zTemp01
    sta OBJ_PIECE_NEXT,y
    inc <zTemp01
    dec <zTemp00
    bne @at0
@at1:
    rts

; @original BySubstate093ECD6B 71:CD6B
; WHAT IT DOES: Goes to the substate's handler.
; HOW: A table of handlers at $CD7D. The handler address is one 16-bit store into zTemp00; A (the high byte, N, Z) is reproduced with XBA.
; Entry: X the object. Exit: as the handler leaves them.
BySubstate093ECD6B:
.a8
.i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
    .a16
    lda BySubstate093ECD6BHandlers,y
    sta <zTemp00
    sep #$20
    .a8
    xba
    jmp (zTemp00)

; @original LungeFromHolder093E 71:CD83
; WHAT IT DOES: Aims from the holder's hit box (OBJ_WORK_L) at speed $0400, a random half-angle off, with a wait of $14.
; HOW: AngleToPoint and SetVelocityFromAngle. The holder's X plus the unsigned offset is one 16-bit add into zTemp08-09, its Y a 16-bit copy to zTemp0A-0B, the speed $0400 a 16-bit store; no flag the original left is read after.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
LungeFromHolder093E:
.a8
.i8
    ldy OBJ_WORK_L,x
    lda OBJ_HITBOX_DX,y
    sta <zTemp00
    lda OBJ_FACING_LEFT,y
    beq @at0
    lda <zTemp00
    eor #$FF
    inc a
    sta <zTemp00
@at0:
    tya
    asl a
    tay
    rep #$20
    .a16
    lda <zTemp00
    and #$00FF
    clc
    adc OBJ_X,y
    sta <zTemp08
    lda OBJ_Y,y
    sta <zTemp0A
    sep #$20
    .a8
    CALL VecAngleToPoint
    sta <zTemp02
    rep #$20
    .a16
    lda #$0400
    sta <zTemp00
    sep #$20
    .a8
    CALL VecNextRandom
    and #$01
    tay
    lda <zTemp02
    clc
    adc LungeFromHolder093EOffsets,y
    CALL VecSetVelocityFromAngle
    lda #$14
    sta OBJ_WORK_K,x
    inc OBJ_SUBSTATE,x
    rts

; @original LungeAway093E 71:CDD7
; WHAT IT DOES: Steps the list at $CDF3 and moves; the wait over, reloads $14 and goes on.
; HOW: A countdown. The list pointer zTemp10-11 is one 16-bit store.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
LungeAway093E:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(LungeAway093EList)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    CALL VecApplyVelocity
    dec OBJ_WORK_K,x
    bne @at0
    lda #$14
    sta OBJ_WORK_K,x
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original CountThenState3_093E 71:CE02
; WHAT IT DOES: The wait over, state 3 from its start.
; HOW: A countdown.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
CountThenState3_093E:
.a8
.i8
    dec OBJ_WORK_K,x
    bne @at0
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$03
    sta OBJ_STATE,x
@at0:
    rts

; @original DieWithSparks093E 71:CE13
; WHAT IT DOES: Substate 0: frame $43 and a count of $40. Then falls, cleared at the count's end, sparking at eight counts.
; HOW: SparkOfRow093E.
; PORT: routines of other files by CALL and JUMP; a branch to another file as the opposite branch round a JUMP.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler). At a count it goes on to
; SparkOfRow093E with the row.
DieWithSparks093E:
.a8
.i8
    lda OBJ_SUBSTATE,x
    bne @at0
    lda #$43
    sta OBJ_FRAME,x
    lda #$40
    sta OBJ_RAIN_COUNT,x
    inc OBJ_SUBSTATE,x
    rts
@at0:
    CALL VecApplyGravityUnlimited
    CALL VecApplyVelocityY
    dec OBJ_RAIN_COUNT,x
    bne @at1
    JUMP VecClearObject
@at1:
    ldy #$00
@at2:
    lda OBJ_RAIN_COUNT,x
    cmp DieWithSparks093ETimes,y
    bne @sk1
    JUMP SparkOfRow093E
@sk1:
    iny
    cpy #$08
    bcc @at2
    rts

; @original FlameBurst093E 71:CE90
; WHAT IT DOES: State 0 loads it with sound $26; later steps the list at $CED6 and takes the hit box the frame names, cleared at the end.
; HOW: A box table by frame from $70. The list pointer zTemp10-11 is one 16-bit store.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler). Y at SoundCommand is passed
; as 0: it only pushes and pulls it back, and nothing reads it after (Jeff, 2026-11-28).
FlameBurst093E:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    lda #$26
    CALL VecSoundCommand
    rts
@at0:
    rep #$20
    .a16
    lda #.loword(FlameBurst093EList)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at1
    JUMP VecClearObject
@at1:
    lda OBJ_FRAME,x
    sec
    sbc #$70
    cmp #$05
    bcc @at2
    lda #$05
@at2:
    asl a
    asl a
    tay
    lda FlameBurst093EBoxes,y
    sta OBJ_HITBOX_DX,x
    lda FlameBurst093EBoxes+1,y
    sta OBJ_HITBOX_DY,x
    lda FlameBurst093EBoxes+2,y
    sta OBJ_HITBOX_HALF_W,x
    lda FlameBurst093EBoxes+3,y
    sta OBJ_HITBOX_HALF_H,x
    rts

; @original LaunchFlame093E 71:CEED
; WHAT IT DOES: State 0: loads it, steps once at -$18 upward with the facing's X, then takes an angle from the facing and its number at $0140; later flies ($CF28).
; HOW: SetVelocityFromAngle. Only the high bytes of OBJ_VX and OBJ_VY are written (byte data); the speed $0140 is a 16-bit store.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
LaunchFlame093E:
.a8
.i8
    lda OBJ_STATE,x
    bne FlyFlame093E
    CALL VecLoadObjectRecord
    ldy OBJ_FACING_LEFT,x
    phx
    txa
    asl a
    tax
    lda LaunchFlame093ESpeeds,y
    sta OBJ_VX+1,x
    lda #$E8
    sta OBJ_VY+1,x
    plx
    CALL VecApplyVelocity
    lda LaunchFlame093EAngles,y
    ldy OBJ_PIECE_NEXT,x
    clc
    adc LaunchFlame093ESpread,y
    pha
    rep #$20
    .a16
    lda #$0140
    sta <zTemp00
    sep #$20
    .a8
    pla
    JUMP VecSetVelocityFromAngle

; @original FlyFlame093E 71:CF28
; WHAT IT DOES: Steps the list at $CF41; on the first screen moves, else cleared.
; HOW: StepObjectFrames. The list pointer zTemp10-11 is one 16-bit store.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
FlyFlame093E:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(FlyFlame093EList)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    txa
    asl a
    tay
    lda OBJ_X+1,y
    ora OBJ_Y+1,y
    beq @at0
    JUMP VecClearObject
@at0:
    JUMP VecApplyVelocity

; @original HeadChecksThenBody093E 71:CF99
; WHAT IT DOES: Counts, faces the player in some states, checks for a hit, sets the hit box, goes to the state's handler and drives the body ($D032).
; HOW: The calls in turn.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler). It goes on to
; DriveBodyBelow093F.
HeadChecksThenBody093E:
.a8
.i8
    inc OBJ_RAIN_COUNT,x
    jsr FacePlayerInSomeStates093E
    jsr State5WhenHit093E
    jsr SetHitBoxByFrame093F
    jsr ByState093ECFAB
    jmp DriveBodyBelow093F

; @original ByState093ECFAB 71:CFAB
; WHAT IT DOES: Goes to the state's handler.
; HOW: A table of handlers at $CFBD. The handler address is one 16-bit store into zTemp00; A (the high byte, N, Z) is reproduced with XBA.
; Entry: X the object. Exit: as the handler leaves them; HeadChecksThenBody093E reads only X after it.
ByState093ECFAB:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda ByState093ECFABHandlers,y
    sta <zTemp00
    sep #$20
    .a8
    xba
    jmp (zTemp00)

; @original FacePlayerInSomeStates093E 71:CFC9
; WHAT IT DOES: Faces the player in the states the table at $CFDA marks.
; HOW: SideOfPlayer.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: X kept; HeadChecksThenBody093E reads no register after it.
FacePlayerInSomeStates093E:
.a8
.i8
    ldy OBJ_STATE,x
    lda FacePlayerInSomeStates093EFaced,y
    beq @at0
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
@at0:
    rts

; @original State5WhenHit093E 71:CFEA
; WHAT IT DOES: Under state 5, a hit goes to state 5 from its start.
; HOW: Two tests.
; Entry: X the object. Exit: X kept; HeadChecksThenBody093E reads no register after it.
State5WhenHit093E:
.a8
.i8
    lda OBJ_STATE,x
    cmp #$05
    bcs @at0
    lda OBJ_HIT_STATUS,x
    and #$80
    beq @at0
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$05
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at0:
    rts

; @original SetHitBoxByFrame093F 71:D007
; WHAT IT DOES: The hit box the frame names (up to $23), its half width widened by 8.
; HOW: A four-byte table.
; Entry: X the object. Exit: X kept; HeadChecksThenBody093E reads no register after it.
SetHitBoxByFrame093F:
.a8
.i8
    lda OBJ_FRAME,x
    sec
    sbc #$01
    cmp #$22
    bcc @at0
    lda #$22
@at0:
    asl a
    asl a
    tay
    lda SetHitBoxByFrame093FBoxes,y
    sta OBJ_HITBOX_DX,x
    lda SetHitBoxByFrame093FBoxes+1,y
    sta OBJ_HITBOX_DY,x
    lda SetHitBoxByFrame093FBoxes+2,y
    clc
    adc #$08
    sta OBJ_HITBOX_HALF_W,x
    lda SetHitBoxByFrame093FBoxes+3,y
    sta OBJ_HITBOX_HALF_H,x
    rts

; @original DriveBodyBelow093F 71:D032
; WHAT IT DOES: With health under $17, once: puts the slot below in its next state and clears its pace bits. Else the slot below takes this place, facing and attribute, thrown at the frame's speed turned by facing, and moves one step.
; HOW: CopyObjectPlace and ApplyVelocity. Only the high bytes of the slot below's OBJ_VX and OBJ_VY are written (byte data).
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
DriveBodyBelow093F:
.a8
.i8
    lda OBJ_WORK_J,x
    bne @at2
    lda OBJ_HEALTH,x
    cmp #$17
    bcs @at0
    inc OBJ_STATE-1,x
    inc OBJ_WORK_J,x
    lda OBJ_PACE,x
    and #$FC
    sta OBJ_PACE,x
    rts
@at0:
    txa
    tay
    dey
    CALL VecCopyObjectPlace
    lda OBJ_FACING_LEFT,x
    sta OBJ_FACING_LEFT,y
    lda OBJ_SPRITE_ATTR,x
    sta OBJ_SPRITE_ATTR,y
    phx
    lda OBJ_FRAME,x
    sec
    sbc #$01
    asl a
    tax
    lda DriveBodyBelow093FSpeeds+1,x
    pha
    lda DriveBodyBelow093FSpeeds,x
    pha
    tya
    asl a
    tax
    pla
    sta OBJ_VX+1,x
    pla
    sta OBJ_VY+1,x
    plx
    SXY_KEEP
    lda OBJ_FACING_LEFT,x
    beq @at1
    CALL VecNegateVelocityX
@at1:
    CALL VecApplyVelocity
    SXY_KEEP
@at2:
    rts

