; stage06_more_c: asm/rondo/object/stage06_more_c.s converted for the SA-1 (every routine of the original).
; Conventions: snes/game/CONVENTIONS.md and snes/game/player_input.s's head. Frame lists and tables the routines read are the
; overlay's own bytes, read from the disc at build time by the `; @disc` lines below (the lists are the pointers StepObjectFrames takes).

.p816
.include "state.inc"
.include "huc.inc"

.export RunByState0A9A, SwingDirectionAbout40_0A9B, LastPartBecomeKind2C0A9B, RunByState0A9B_379
.export LoadRecordAndEvent0A9B, RunByState0A9B_3D0, FallAndMove0A9B, RunByState0A9B_419
.export BuildListsUntilScrollY6_0A9B, RunByState0A9B_560, CountLightHitsThenState0A9B, RunByStartArg0A9B
.export RunBySubstate0A9B, LightHitCheckByArg0A9B, StartWithTwoKindCB0A9B, PlayUntilHitThenBurst0A9B
.export StartKindCBFrom38_0A9B, ShowFrameByArg0A9C, SinkPairWhileStoodOn0A9C, MarkAndSoundAB0A9C
.export ShakeThenDropOnPair0A9C, FallWhenSlotBeforeGone0A9C, RiseToYInA0A9C, StartKind27InXRange0A9D
.export PlainReturn0A9D, StartKind27InY0A9D, PlayerXInRange0A9D, FacePlayerThenChoose0A9D, SetWorkD4_0A9E
.export ApproachUntilNear0A9E, WalkByWorkE0A9E, StopAtLedgeOrWall0A9E, BackAwayUntilFar0A9E
.export AttackListSpawn2D0A9E, RunBySubstate0A9E_297, JumpAfterList0A9E, ListThenState3_0A9E
.export RunBySubstate0A9E_684, RunByState0A9F_010, ByStateThenFollow0A9F, RunByState0A9F_0F6, CountThenArm0A9F
.export CarryChecksThenByState0A9F, LightHitDropThenState4_0A9F, LoadRecordAndEvent0A9F, RunBySubstate0A9F_49A
.export ChecksThenByState0A9F, AdvanceUntilClose0A9F, CountToState6_0A9F, BackOffUntilFar0A9F
.export RunBySubstate0A9F_706, LungeOnFramesB7_0A9F, RunByState0AA0, BecomeKind9BAndStop0A9A_B370
.export ReturnOnly0AA0_DB93, PlayerInState2Check0A9B_B653

.segment "CODE"
.a8
.i8


; @disc load stage 6
; @disc code RunByState0A9AHandlers 70:AFC9 4 pick=AFD1:LoadAndArmLastPart0A9A,AFF9:CountDownThenState0A9A,B006:SwingDirectionAbout40_0A9B,B370:BecomeKind9BAndStop0A9A_B370
; @disc code RunByState0A9B_379Handlers 70:B38B 3 pick=B391:LoadRecordAndEvent0A9B,B397:SoundWhenSlot29Low0A9B,B3AC:SetLevelYSteps0A9B
; @disc code RunByState0A9B_3D0Handlers 70:B3E2 3 pick=B3E8:LoadFrameByArg0A9B,B3F5:RecordThenSpeedByArg0A9B,B413:FallAndMove0A9B
; @disc code RunByState0A9B_419Handlers 70:B42B 4 pick=40D2:VecLoadObjectRecord,B433:ContactWhilePlayerMovesY0A9B,B45B:ContactThenCountDown0A9B,B46F:PlayListByWorkE0A9B
; @disc code RunByStartArg0A9BHandlers 70:B55C 1 pick=B5D5:RunBySubstate0A9B
; @disc code LightHitCheckByArg0A9BChecks 70:B55E 1 pick=B653:PlayerInState2Check0A9B_B653
; @disc code RunByState0A9B_560Handlers 70:B572 3 pick=B578:LoadBoxAndWaitByArg0A9B,B5AA:CountLightHitsThenState0A9B,B5C3:RunByStartArg0A9B
; @disc code RunBySubstate0A9BHandlers 70:B5E7 2 pick=B5EB:FrameAndWaitByArg0A9B,B603:RiseThenBecomeKind0A9B
; @disc bytes PlayerXInRange0A9DRanges 71:C626 8
; @disc bytes WalkByWorkE0A9ESpeeds 71:C96C 2
; @disc bytes AttackListSpawn2D0A9EWaits 71:CA8F 8
; @disc code RunBySubstate0A9E_297Handlers 71:CAA9 3 pick=CAAF:JumpAfterList0A9E,CAF9:LandThenSubstateOn0A9E,CB04:ListThenState3_0A9E
; @disc bytes JumpAfterList0A9ESpeeds 71:CAF7 2
; @disc code RunBySubstate0A9E_684Handlers 71:CE96 4 pick=CE9E:PickMoveAtRandom0A9E,CF04:ThrowKindByWorkI0A9E,CF49:PlayListByWorkIJ0A9E,CF85:RepeatOrStand0A9E
; @disc code RunByState0A9F_010Handlers 71:D022 3 pick=D028:SetFlightAndSpawnKind33_0A9F,D085:WaitThenArmFollowY0A9F,D0B4:PlayListMoveFall0A9F
; @disc code RunByState0A9F_0F6Handlers 71:D108 3 pick=D10E:MoveAndSpawnKind33_0A9F,D145:CountThenArm0A9F,D15D:PlayBoxedListThenClear0A9F
; @disc code CarryChecksThenByState0A9FHandlers 71:D241 6 pick=D331:LoadRecordAndEvent0A9F,D337:LandThenStateOn0A9F,D342:PlayFaceThenWalk0A9F,D3C3:JumpAtRandomThenLand0A9F,D436:WalkRightCounted0A9F,D49A:RunBySubstate0A9F_49A
; @disc bytes LightHitDropThenState4_0A9FValues 71:D2FB 4
; @disc code RunBySubstate0A9F_49AHandlers 71:D4AC 3 pick=D4B2:PlayListThenRise0A9F_4B2,D4D7:FlyListThenSpawnKind35_0A9F,D506:PlayListMoveYClear0A9F
; @disc code ChecksThenByState0A9FHandlers 71:D56D 9 pick=D621:StartPartsHoldDoors0A9F,D647:StateOnWhenNear60_0A9F,D652:PlayListThenRise0A9F_652,D67E:LandSoundArm0A9F,D693:AdvanceUntilClose0A9F,D6EB:BackOffUntilFar0A9F,D706:RunBySubstate0A9F_706,D8BB:QuarterWorkEThenState5_0AA0,D8ED:LandThenWipe0AA0
; @disc code RunBySubstate0A9F_706Handlers 71:D718 7 pick=D726:NextPatternStep0A9F,D750:ThrowKind38AtFrameC3_0A9F,D7B1:SoundA5ThenSubstateOn0A9F,D7BA:LungeOnFramesB7_0A9F,D7FE:LeapByFacingWithSound0A9F,D822:WaitFallLand0AA0,D885:PlayListThenNextRound0AA0
; @disc bytes ListD7E1_s6 71:D7E1 28
; @disc bytes LungeOnFramesB7_0A9FSpeeds 71:D7FC 2
; @disc code RunByState0AA0Handlers 71:DAAA 5 pick=40D2:VecLoadObjectRecord,DAB4:FollowTwoBackOrHandOff0AA0,DB57:BounceToRest0AA0,DB93:ReturnOnly0AA0_DB93

; @original RunByState0A9A 70:AFB7
; WHAT IT DOES: Runs the handler of the object's state (Stage 06's overlay).
; HOW: A jump table by the state.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
RunByState0A9A:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda RunByState0A9AHandlers,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)

; @original SwingDirectionAbout40_0A9B 70:B006
; WHAT IT DOES: Follows the slot before it and moves, checks its partner or the hit, lets the last part split off,
; then swings its direction (OBJ_WORK_F) about $40: the 16-bit step OBJ_WORK_G:OBJ_WORK_H is added to
; OBJ_WORK_E:OBJ_WORK_F and pulled back by $0A each frame toward $40 (Stage 06's overlay).
; HOW: Three calls, a 16-bit add, a compare with $40 and a 16-bit add or subtract of $0A.
; PORT: routines of other files by CALL and JUMP.
; OBJ_WORK_E/OBJ_WORK_F and OBJ_WORK_G/OBJ_WORK_H are the halves of two angle words kept in four separate byte arrays (not adjacent in memory), so the adds and subtracts with carry stay on bytes.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
SwingDirectionAbout40_0A9B:
.a8
.i8
    CALL FollowPrevThenMove0A9B
    CALL CheckPartnerOrHit0A9B
    jsr LastPartBecomeKind2C0A9B
    lda OBJ_WORK_E,x
    clc
    adc OBJ_WORK_G,x
    sta OBJ_WORK_E,x
    lda OBJ_WORK_F,x
    adc OBJ_WORK_H,x
    sta OBJ_WORK_F,x
    cmp #$40
    bcc @at0
    lda OBJ_WORK_G,x
    sec
    sbc #$0A
    sta OBJ_WORK_G,x
    lda OBJ_WORK_H,x
    sbc #$00
    sta OBJ_WORK_H,x
    rts
@at0:
    lda OBJ_WORK_G,x
    clc
    adc #$0A
    sta OBJ_WORK_G,x
    lda OBJ_WORK_H,x
    adc #$00
    sta OBJ_WORK_H,x
    rts

; @original LastPartBecomeKind2C0A9B 70:B2D8
; WHAT IT DOES: For the last part (OBJ_WORK_I 5): counts OBJ_WORK_J down; at 0, when the player is $28 or more
; away, fewer than two kind $2C are out and a slot from $30 is free, it becomes a kind $2C there and puts the six
; parts (the five slots before it and itself) in state 3 (Stage 06's overlay).
; HOW: DEC; DistanceXToPlayer, CountKind2CFrom30_0A9B, FindFreeSlotFrom30, BecomeKind2CInY0A9B; a loop of six
; stores.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
LastPartBecomeKind2C0A9B:
.a8
.i8
    lda OBJ_WORK_I,x
    cmp #$05
    bne @at0
    lda OBJ_WORK_J,x
    beq @at1
    dec OBJ_WORK_J,x
    rts
@at1:
    CALL VecDistanceXToPlayer
    cmp #$28
    bcc @at0
    CALL CountKind2CFrom30_0A9B
    cmp #$02
    bcs @at0
    CALL VecFindFreeSlotFrom30
    bcc @at0
    CALL BecomeKind2CInY0A9B
    txa
    sec
    sbc #$05
    tay
    lda #$06
    sta <zTemp00
@at2:
    lda #$03
    sta OBJ_STATE,y
    iny
    dec <zTemp00
    bne @at2
@at0:
    rts

; @original RunByState0A9B_379 70:B379
; WHAT IT DOES: Runs the handler of the object's state (Stage 06's overlay).
; HOW: A jump table by the state.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
RunByState0A9B_379:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda RunByState0A9B_379Handlers,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)

; @original LoadRecordAndEvent0A9B 70:B391
; WHAT IT DOES: Loads the object's record and records its event (Stage 06's overlay).
; HOW: LoadObjectRecord, then a tail into RecordObjectEvent.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
LoadRecordAndEvent0A9B:
.a8
.i8
    CALL VecLoadObjectRecord
    JUMP VecRecordObjectEvent

; @original RunByState0A9B_3D0 70:B3D0
; WHAT IT DOES: Runs the handler of the object's state (Stage 06's overlay).
; HOW: A jump table by the state.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
RunByState0A9B_3D0:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda RunByState0A9B_3D0Handlers,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)

; @original FallAndMove0A9B 70:B413
; WHAT IT DOES: Lets the object fall with gravity and moves it by its speeds (Stage 06's overlay).
; HOW: ApplyGravityUnlimited, then a tail into ApplyVelocity.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
FallAndMove0A9B:
.a8
.i8
    CALL VecApplyGravityUnlimited
    JUMP VecApplyVelocity

; @original RunByState0A9B_419 70:B419
; WHAT IT DOES: Runs the handler of the object's state; state 0's is LoadObjectRecord itself (Stage 06's overlay).
; HOW: A jump table by the state.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
RunByState0A9B_419:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda RunByState0A9B_419Handlers,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)

; @original BuildListsUntilScrollY6_0A9B 70:B4CF
; WHAT IT DOES: State 0 loads the record, builds the stage lists of section 3 (zField82 3 for ExpandStageListsI,
; then 2) and sets zField86 7; with OBJ_START_ARG set it also sets zField82 3, becomes kind $C2 in state 0 at X
; $0080, Y $00FE with OBJ_START_ARG $0D and starts list $87 on list channel 4. Later states wait for the scroll's Y
; high byte to be 6, then clear CameraMode, set zField82 2 and remove the object (Stage 06's overlay).
; HOW: LoadObjectRecord, ExpandStageListsI, stores, StartListChannelKind2; a compare, ClearObject.
; PORT: the words of a slot are 16-bit where the original carries or sets both bytes, else 8-bit (the slot doubled in an index register); routines of other files by CALL and JUMP.
; OBJ_X = $0080 and OBJ_Y = $00FE are 16-bit stores (A, N, Z differ; the next load sets A).
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
BuildListsUntilScrollY6_0A9B:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    lda #$03
    sta <zField82
    phx
    CALL ExpandStageListsI
    plx
    lda #$02
    sta <zField82
    lda #$07
    sta <zField86
    lda OBJ_START_ARG,x
    beq @at1
    lda #$03
    sta <zField82
    lda #$C2
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    txa
    asl a
    tay
    rep #$20
.a16
    lda #$0080
    sta OBJ_X,y
    lda #$00FE
    sta OBJ_Y,y
    sep #$20
.a8
    lda #$0D
    sta OBJ_START_ARG,x
    phx
    lda #$87
    ldx #$04
    CALL VecStartListChannelKind2
    plx
@at1:
    rts
@at0:
    lda ScrollYHiScreen
    cmp #$06
    bne @at2
    stz CameraMode
    lda #$02
    sta <zField82
    JUMP VecClearObject
@at2:
    rts

; @original RunByState0A9B_560 70:B560
; WHAT IT DOES: Runs the handler of the object's state (Stage 06's overlay).
; HOW: A jump table by the state.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
RunByState0A9B_560:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda RunByState0A9B_560Handlers,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)

; @original CountLightHitsThenState0A9B 70:B5AA
; WHAT IT DOES: While the light-hit check passes, counts OBJ_WORK_E down and at 0 steps the state on; when it
; fails, sets OBJ_WORK_E back to OBJ_WORK_D (Stage 06's overlay).
; HOW: LightHitCheckByArg0A9B's carry; DEC or INC; a copy.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
CountLightHitsThenState0A9B:
.a8
.i8
    jsr LightHitCheckByArg0A9B
    bcc @at0
    lda OBJ_WORK_E,x
    beq @at1
    dec OBJ_WORK_E,x
    rts
@at1:
    inc OBJ_STATE,x
    rts
@at0:
    lda OBJ_WORK_D,x
    sta OBJ_WORK_E,x
    rts

; @original RunByStartArg0A9B 70:B5C3
; WHAT IT DOES: Runs the handler that OBJ_START_ARG picks (Stage 06's overlay).
; HOW: A jump table by OBJ_START_ARG.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
RunByStartArg0A9B:
.a8
.i8
    lda OBJ_START_ARG,x
    asl a
    tay
    rep #$20
.a16
    lda RunByStartArg0A9BHandlers,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)

; @original RunBySubstate0A9B 70:B5D5
; WHAT IT DOES: Runs the handler of the object's substate (Stage 06's overlay).
; HOW: A jump table by the substate.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
RunBySubstate0A9B:
.a8
.i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
.a16
    lda RunBySubstate0A9BHandlers,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)

; @original LightHitCheckByArg0A9B 70:B633
; WHAT IT DOES: Clears the object's OBJ_INVULN_TIMER; hit lightly (OBJ_HIT_TAKEN 1 to 4) it runs the check
; OBJ_START_ARG picks (for 0, $B653: whether the player is in state 2), otherwise it says no (Stage 06's overlay).
; HOW: A store, a compare, a jump table by OBJ_START_ARG; CLC.
; Entry: X the object. Exit: C set when the check passes; C clear when it fails or the object was not hit lightly.
LightHitCheckByArg0A9B:
.a8
.i8
    stz OBJ_INVULN_TIMER,x
    lda OBJ_HIT_TAKEN,x
    beq @at0
    cmp #$05
    bcs @at0
    lda OBJ_START_ARG,x
    asl a
    tay
    rep #$20
.a16
    lda LightHitCheckByArg0A9BChecks,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)
@at0:
    clc
    rts

; @original StartWithTwoKindCB0A9B 70:B71C
; WHAT IT DOES: State 0 loads the record, sets zRasterStage 4, starts two kind $CB objects in slots from $38 that
; keep its slot, sets its hit box half height $0C and sprite set 6, and plays its frame list; later states go on at
; $B744 (Stage 06's overlay).
; HOW: LoadObjectRecord, two calls of StartKindCBFrom38_0A9B, stores, a fall into PlayFixedList0A9B.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
StartWithTwoKindCB0A9B:
.a8
.i8
    lda OBJ_STATE,x
    bne PlayUntilHitThenBurst0A9B
    CALL VecLoadObjectRecord
    lda #$04
    sta <zRasterStage
    jsr StartKindCBFrom38_0A9B
    jsr StartKindCBFrom38_0A9B
    lda #$0C
    sta OBJ_HITBOX_HALF_H,x
    lda #$06
    sta OBJ_SPRITE_SET,x
    JUMP PlayFixedList0A9B

; @original PlayUntilHitThenBurst0A9B 70:B744
; WHAT IT DOES: Plays the frame list; on a damaging hit (OBJ_HIT_TAKEN 5 or more) records its event, becomes the
; kind in OBJ_START_ARG in state 0 with OBJ_INVULN_TIMER $10, plays sound $19, and starts three kind $CA
; (OBJ_WORK_D 1 and 2 for the second and third) and a kind $9C in free slots from $30, as long as slots are found
; (Stage 06's overlay).
; HOW: PlayFixedList0A9B, a compare, RecordObjectEvent, stores, SoundCommand, four FindFreeSlotFrom30 and
; StartObjectAtPlace.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
PlayUntilHitThenBurst0A9B:
.a8
.i8
    CALL PlayFixedList0A9B
    lda OBJ_HIT_TAKEN,x
    cmp #$05
    bcc @at0
    CALL VecRecordObjectEvent
    lda OBJ_START_ARG,x
    sta OBJ_KIND,x
    lda #$10
    sta OBJ_INVULN_TIMER,x
    stz OBJ_STATE,x
    lda #$19
    CALL VecSoundCommand
    CALL VecFindFreeSlotFrom30
    bcc @at0
    lda #$CA
    CALL VecStartObjectAtPlace
    CALL VecFindFreeSlotFrom30
    bcc @at0
    lda #$CA
    CALL VecStartObjectAtPlace
    lda #$01
    sta OBJ_WORK_D,y
    CALL VecFindFreeSlotFrom30
    bcc @at0
    lda #$CA
    CALL VecStartObjectAtPlace
    lda #$02
    sta OBJ_WORK_D,y
    CALL VecFindFreeSlotFrom30
    bcc @at0
    lda #$9C
    CALL VecStartObjectAtPlace
@at0:
    rts

; @original StartKindCBFrom38_0A9B 70:B796
; WHAT IT DOES: Starts a kind $CB at the object's place in the first empty slot from $38, with the object's slot in
; its OBJ_START_ARG (Stage 06's overlay).
; HOW: FreeSlotFrom38_0A9B, StartObjectAtPlace, a store.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
StartKindCBFrom38_0A9B:
.a8
.i8
    CALL FreeSlotFrom38_0A9B
    bcc @at0
    lda #$CB
    CALL VecStartObjectAtPlace
    txa
    sta OBJ_START_ARG,y
@at0:
    rts

; @original ShowFrameByArg0A9C 70:B9AA
; WHAT IT DOES: In state 0 loads the record and shows the frame in OBJ_START_ARG with sprite set 6 (Stage 06's
; overlay).
; HOW: LoadObjectRecord and two stores.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
ShowFrameByArg0A9C:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    lda OBJ_START_ARG,x
    sta OBJ_FRAME,x
    lda #$06
    sta OBJ_SPRITE_SET,x
@at0:
    rts

; @original SinkPairWhileStoodOn0A9C 70:BB2B
; WHAT IT DOES: A pair of slots (the object and the one after it) that the player stands on: in state 1, standing
; on it while not rising, it sinks a pixel a frame down to Y $A9 while the pair in OBJ_START_ARG rises a pixel and
; slot $2E shakes about slot $2F's place, with sound $AB once (stopped by ad_stop when he steps off); in state 2
; the first pair (OBJ_START_ARG 0) rises at speed 3 to Y $90, the other, once OBJ_WORK_D is set, sinks while its
; partner rises, and with the player above Y $10 sets zField83 5, zField87 0 and zSubStep 2; from state 3 it
; springs back to Y $90 with its second slot $A0 above, and dips once at Y speed $1C0 when the player lands on it
; at X $48 or more (Stage 06's overlay).
; HOW: ContactWithPlayer with a $1A by 6 box, 16-bit INC and DEC of the Y positions, RandomMinusOneToOne0A9C,
; ApplyVelocity on both slots, RiseToYInA0A9C.
; PORT: the words of a slot are 16-bit where the original carries or sets both bytes, else 8-bit (the slot doubled in an index register); routines of other files by CALL and JUMP.
; The pair's second slot (X+1) is reached through the doubled slot plus 2. Slot 0's OBJ_VY sign is one 16-bit load (N, kept by SEP for BMI); the lowered pair's second OBJ_Y is counted up and down as a word (16-bit INC and DEC: the original's carry and borrow into the high byte), the first slot's OBJ_Y low byte alone is counted (8-bit, no carry, as the original); the rising second Y is OBJ_Y less $00A0 by a 16-bit subtract; OBJ_VY = $01C0 is one 16-bit store; the speeds' high bytes alone ($03, $FD) and the low bytes of OBJ_X and OBJ_Y are 8-bit.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
SinkPairWhileStoodOn0A9C:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    lda OBJ_START_ARG,x
    beq @lb545
    jmp @at1
@lb545:
    CALL VecRecordObjectEvent
    inx
    CALL VecRecordObjectEvent
    dex
    inc OBJ_WORK_D,x
    inc OBJ_STATE,x
    jmp MarkAndSoundAB0A9C
@at4:
    lda OBJ_WORK_F,x
    beq @at2
    CALL BiosAdStop
    stz OBJ_WORK_F,x
@at2:
    rts
@at0:
    dec a
    beq @lb562
    jmp @at3
@lb562:
    lda #$1A
    sta <zTemp08
    lda #$06
    sta <zTemp09
    CALL ContactWithPlayer
    bcc @at4
    rep #$20
.a16
    lda OBJ_VY
    sep #$20
.a8
    bmi @at4
    txa
    asl a
    tay
    lda OBJ_Y,y
    cmp #$A9
    bcs @at4
    CALL SoundOnce0A9C
    phx
    txa
    asl a
    tax
    inc OBJ_Y,x
    rep #$20
.a16
    inc OBJ_Y+2,x
    sep #$20
.a8
    plx
    lda OBJ_START_ARG,x
    phx
    asl a
    tax
    dec OBJ_Y,x
    rep #$20
.a16
    dec OBJ_Y+2,x
    sep #$20
.a8
    ldx #$2E
    CALL RandomMinusOneToOne0A9C
    pha
    txa
    asl a
    tay
    pla
    clc
    adc OBJ_X+2,y
    sta OBJ_X,y
    CALL RandomMinusOneToOne0A9C
    pha
    txa
    asl a
    tay
    pla
    clc
    adc OBJ_Y+2,y
    sta OBJ_Y,y
    plx
@at1:
    rts
@at10:
    txa
    asl a
    tay
    lda OBJ_Y,y
    cmp #$90
    bcs @at7
    lda #$90
    sta OBJ_Y,y
    lda #$F0
    sta OBJ_Y+2,y
    inc OBJ_STATE,x
    rts
@at7:
    txa
    bra @at8
@at3:
    dec a
    bne @at9
    lda #$1A
    sta <zTemp08
    lda #$06
    sta <zTemp09
    CALL ContactWithPlayer
    lda OBJ_START_ARG,x
    beq @at10
    lda OBJ_WORK_D,x
    beq @at1
    CALL SoundOnce0A9C
    txa
    asl a
    tay
    lda #$03
    sta OBJ_VY+1,y
    sta OBJ_VY+3,y
    CALL VecApplyVelocity
    inx
    CALL VecApplyVelocity
    dex
    lda OBJ_START_ARG,x
@at8:
    phx
    tax
    asl a
    tay
    lda #$FD
    sta OBJ_VY+1,y
    sta OBJ_VY+3,y
    CALL VecApplyVelocity
    inx
    CALL VecApplyVelocity
    dex
    plx
    lda OBJ_Y
    cmp #$10
    bcc @lb649
    jmp @at1
@lb649:
    lda #$05
    sta <zField83
    stz <zField87
    lda #$02
    sta <zSubStep
    rts
@at9:
    lda #$90
    jsr RiseToYInA0A9C
    txa
    asl a
    tay
    rep #$20
.a16
    sec
    lda OBJ_Y,y
    sbc #$00A0
    sta OBJ_Y+2,y
    sep #$20
.a8
    lda #$1A
    sta <zTemp08
    lda #$06
    sta <zTemp09
    CALL ContactWithPlayer
    bcc @at11
    lda OBJ_WORK_E,x
    bne @at12
    lda OBJ_X
    cmp #$48
    bcc @at12
    CALL SoundOnce0A9C
    txa
    asl a
    tay
    rep #$20
.a16
    lda #$01C0
    sta OBJ_VY,y
    sep #$20
.a8
    inc OBJ_WORK_E,x
@at12:
    rts
@at11:
    stz OBJ_WORK_E,x
    rts

; @original MarkAndSoundAB0A9C 70:BC6C
; WHAT IT DOES: Sets OBJ_WORK_F on and plays sound $AB: the second half of SoundOnce0A9C, which state 0 of
; SinkPairWhileStoodOn0A9C enters directly (Stage 06's overlay).
; HOW: INC, then SoundCommand.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
MarkAndSoundAB0A9C:
.a8
.i8
    inc OBJ_WORK_F,x
    lda #$AB
    CALL VecSoundCommand
    JUMP ReturnAfterSound0A9C

; @original ShakeThenDropOnPair0A9C 70:BC75
; WHAT IT DOES: State 0 loads the record; state 1 waits for a damaging hit, then shakes about the next slot's place
; for $18 frames; after that it falls, and on coming within 8 pixels above the slot in OBJ_START_ARG it records its
; event, steps that slot's state and OBJ_WORK_D on and the state of the slot in that one's OBJ_START_ARG (recording
; the events of both pairs), then falls on at Y speed 3 and is removed once its Y high byte is set and its Y low
; byte is $80 or more (Stage 06's overlay).
; HOW: A compare of OBJ_HIT_TAKEN, DEC, RandomMinusTwoToTwo0A9C, a gravity add of $28, ApplyVelocity,
; RecordObjectEvent, ClearObject.
; PORT: the words of a slot are 16-bit where the original carries or sets both bytes, else 8-bit (the slot doubled in an index register); routines of other files by CALL and JUMP.
; OBJ_VY += $0028 is one 16-bit add (the original's INC of the high byte on carry); the shake and the copies between a pair's slots move low bytes of OBJ_X and OBJ_Y alone, and the fall tests OBJ_Y by its halves and sets OBJ_VY's high byte alone: 8-bit accesses by the slot doubled in Y.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
ShakeThenDropOnPair0A9C:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    JUMP VecLoadObjectRecord
@at0:
    dec a
    bne @at1
    lda OBJ_HIT_TAKEN,x
    cmp #$05
    bcs @lb720
    jmp @at2
@lb720:
    lda #$18
    sta OBJ_WORK_D,x
    inc OBJ_STATE,x
    rts
@at1:
    dec a
    beq @lb727
    jmp @at3
@lb727:
    dec OBJ_WORK_D,x
    beq @at4
    CALL RandomMinusTwoToTwo0A9C
    pha
    txa
    asl a
    tay
    pla
    clc
    adc OBJ_X+2,y
    sta OBJ_X,y
    CALL RandomMinusTwoToTwo0A9C
    pha
    txa
    asl a
    tay
    pla
    clc
    adc OBJ_Y+2,y
    sta OBJ_Y,y
    rts
@at4:
    inc OBJ_STATE,x
    txa
    asl a
    tay
    lda OBJ_X+2,y
    sta OBJ_X,y
    lda OBJ_Y+2,y
    sta OBJ_Y,y
@at2:
    rts
@at3:
    lda OBJ_WORK_E,x
    beq @lb749
    jmp @at5
@lb749:
    txa
    asl a
    tay
    rep #$20
.a16
    clc
    lda OBJ_VY,y
    adc #$0028
    sta OBJ_VY,y
    sep #$20
.a8
@at6:
    CALL VecApplyVelocity
    ldy OBJ_START_ARG,x
    phx
    tya
    asl a
    tax
    lda OBJ_Y,x
    plx
    pha
    txa
    asl a
    tay
    pla
    sec
    sbc OBJ_Y,y
    bcc @at7
    cmp #$08
    bcs @at2
@at7:
    inc OBJ_WORK_E,x
    CALL VecRecordObjectEvent
    lda OBJ_START_ARG,x
    phx
    tax
    inc OBJ_STATE,x
    inc OBJ_WORK_D,x
    CALL VecRecordObjectEvent
    inx
    CALL VecRecordObjectEvent
    dex
    lda OBJ_START_ARG,x
    tax
    inc OBJ_STATE,x
    CALL VecRecordObjectEvent
    inx
    CALL VecRecordObjectEvent
    dex
    plx
    txa
    asl a
    tay
    lda #$03
    sta OBJ_VY+1,y
    rts
@at5:
    CALL VecApplyVelocity
    txa
    asl a
    tay
    lda OBJ_Y+1,y
    bne @lb791
    jmp @at2
@lb791:
    lda OBJ_Y,y
    bmi @lb793
    jmp @at2
@lb793:
    JUMP VecClearObject

; @original FallWhenSlotBeforeGone0A9C 70:BD2F
; WHAT IT DOES: State 0 loads the record with frame $11 and sprite set 6; then, with a Y speed and the slot before
; it empty, stops the ADPCM sound the first time (OBJ_WORK_D) and moves by its speeds (Stage 06's overlay).
; HOW: LoadObjectRecord, stores; tests of the Y speed and the kind of X - 1, ad_stop, ApplyVelocity.
; PORT: the words of a slot are 16-bit where the original carries or sets both bytes, else 8-bit (the slot doubled in an index register); routines of other files by CALL and JUMP.
; OBJ_VY's high byte alone is tested for zero: 8-bit read by Y doubled.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
FallWhenSlotBeforeGone0A9C:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    lda #$11
    sta OBJ_FRAME,x
    lda #$06
    sta OBJ_SPRITE_SET,x
    rts
@at0:
    txa
    asl a
    tay
    lda OBJ_VY+1,y
    beq @at1
    lda OBJ_KIND-1,x
    bne @at1
    lda OBJ_WORK_D,x
    bne @at2
    inc OBJ_WORK_D,x
    CALL BiosAdStop
@at2:
    CALL VecApplyVelocity
@at1:
    rts

; @original RiseToYInA0A9C 70:BD5B
; WHAT IT DOES: Moves the object by its Y speed, speeding it up by $40 a frame while it is below the Y in A; at or
; above that Y puts it there and stops it, stopping the ADPCM sound if OBJ_WORK_F is set (Stage 06's overlay).
; HOW: ApplyVelocityY, a compare, a 16-bit subtract, stores, ad_stop.
; PORT: the words of a slot are 16-bit where the original carries or sets both bytes, else 8-bit (the slot doubled in an index register); routines of other files by CALL and JUMP.
; OBJ_Y's low byte alone is compared with the target and set (8-bit); OBJ_VY -= $0040 is one 16-bit subtract and OBJ_VY = 0 one 16-bit store.
; Entry: X the object; A the Y to rise to. Exit: A, X, Y and the flags as its last instruction or call left them.
RiseToYInA0A9C:
.a8
.i8
    sta <zTemp00
    CALL VecApplyVelocityY
    txa
    asl a
    tay
    lda OBJ_Y,y
    cmp <zTemp00
    beq @at0
    bcc @at0
    rep #$20
.a16
    sec
    lda OBJ_VY,y
    sbc #$0040
    sta OBJ_VY,y
    sep #$20
.a8
    rts
@at0:
    txa
    asl a
    tay
    lda <zTemp00
    sta OBJ_Y,y
    rep #$20
.a16
    lda #$0000
    sta OBJ_VY,y
    sep #$20
.a8
    lda OBJ_WORK_F,x
    beq @at1
    CALL BiosAdStop
    stz OBJ_WORK_F,x
@at1:
    rts

; @original StartKind27InXRange0A9D 71:C5AA
; WHAT IT DOES: State 0 loads the record; later counts the 16-bit OBJ_WORK_D:OBJ_WORK_E down and at 0, with the
; player inside the object's X range and an empty slot in $30 to $32, starts a kind $27 there (Stage 06's overlay).
; HOW: A 16-bit decrement, PlayerXInRange0A9D, a search loop, then $C5DE.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
StartKind27InXRange0A9D:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    JUMP VecLoadObjectRecord
@at0:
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
    jsr PlayerXInRange0A9D
    bcc PlainReturn0A9D
    ldy #$30
@at2:
    lda OBJ_KIND,y
    beq StartKind27InY0A9D
    iny
    cpy #$33
    bcc @at2

; @original PlainReturn0A9D 71:C5DD
; WHAT IT DOES: Returns with the flags as they are; the X range test and the timed start jump here to leave (Stage
; 06's overlay).
; HOW: RTS.
; Entry: nothing. Exit: A, X, Y and the flags as its last instruction or call left them.
PlainReturn0A9D:
.a8
.i8
    rts

; @original StartKind27InY0A9D 71:C5DE
; WHAT IT DOES: Clears slot Y, starts a kind $27 in it at the object's place and sets the object's timer
; OBJ_WORK_D:OBJ_WORK_E to $0080 (Stage 06's overlay).
; HOW: ClearObjectInY, StartObjectAtPlace, two stores.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object; Y the slot. Exit: A, X, Y and the flags as its last instruction or call left them.
StartKind27InY0A9D:
.a8
.i8
    CALL VecClearObjectInY
    lda #$27
    CALL VecStartObjectAtPlace
    stz OBJ_WORK_D,x
    lda #$80
    sta OBJ_WORK_E,x
    rts

; @original PlayerXInRange0A9D 71:C5EF
; WHAT IT DOES: Says whether the player's place across the stage (the scroll's X plus the player's X low byte, with
; the object's X high byte in the high byte) lies in the range OBJ_START_ARG picks, from its low end up to below
; its high end (Stage 06's overlay).
; HOW: Four times OBJ_START_ARG indexes four-byte records; 16-bit compares high byte first.
; PORT: the words of a slot are 16-bit where the original carries or sets both bytes, else 8-bit (the slot doubled in an index register).
; The sum's low byte is ScrollX's low byte plus the player's, its high byte ScrollXHiScreen (a separate byte array) plus the slot's OBJ_X high byte with the carry: not a word in memory, so it stays on bytes (the slot doubled in Y for the one OBJ_X read).
; Entry: X the object. Exit: C set when inside the range; C clear when outside.
PlayerXInRange0A9D:
.a8
.i8
    lda OBJ_START_ARG,x
    asl a
    asl a
    tay
    lda ScrollX
    clc
    adc OBJ_X
    sta <zTemp00
    php
    phx
    txa
    asl a
    tax
    lda OBJ_X+1,x
    plx
    plp
    adc ScrollXHiScreen
    cmp PlayerXInRange0A9DRanges+3,y
    bcc @at0
    beq @at1
@at2:
    clc
    rts
@at1:
    lda <zTemp00
    cmp PlayerXInRange0A9DRanges+2,y
    bcs @at2
@at3:
    sec
    rts
@at0:
    cmp PlayerXInRange0A9DRanges+1,y
    bcc PlainReturn0A9D
    bne @at3
    lda <zTemp00
    cmp PlayerXInRange0A9DRanges,y
    bcc PlainReturn0A9D
    sec
    rts

; @original FacePlayerThenChoose0A9D 71:C7EC
; WHAT IT DOES: Turns the object to face the player, clears OBJ_WORK_D, makes the choice for the player's distance
; and steps the state on (Stage 06's overlay).
; HOW: SideOfPlayer's bit 0, a store, ChooseByPlayerDistance0A9D, INC.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
FacePlayerThenChoose0A9D:
.a8
.i8
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
    stz OBJ_WORK_D,x
    CALL ChooseByPlayerDistance0A9D
    inc OBJ_STATE,x
    rts

; @original SetWorkD4_0A9E 71:C878
; WHAT IT DOES: Sets OBJ_WORK_D to 4 (Stage 06's overlay).
; HOW: One store.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
SetWorkD4_0A9E:
.a8
.i8
    lda #$04
    sta OBJ_WORK_D,x
    rts

; @original ApproachUntilNear0A9E 71:C93F
; WHAT IT DOES: Walks toward the player (OBJ_WORK_E from his side); closer than $4C pixels it goes to state 3; then
; checks the ground ahead (Stage 06's overlay).
; HOW: WalkByWorkE0A9E, SideOfPlayer, DistanceXToPlayer, a store, then $C9E9.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
ApproachUntilNear0A9E:
.a8
.i8
    jsr WalkByWorkE0A9E
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_WORK_E,x
    CALL VecDistanceXToPlayer
    cmp #$4C
    bcs @at0
    lda #$03
    sta OBJ_STATE,x
@at0:
    jmp StopAtLedgeOrWall0A9E

; @original WalkByWorkE0A9E 71:C959
; WHAT IT DOES: Faces the player and plays frame list 0; as each step begins, takes the X speed OBJ_WORK_E picks
; ($FC left, $04 right) and moves across (Stage 06's overlay).
; HOW: FacePlayerPlayList0A9E with Y 0, its carry, a table read, ApplyVelocityX.
; PORT: the words of a slot are 16-bit where the original carries or sets both bytes, else 8-bit (the slot doubled in an index register); routines of other files by CALL and JUMP.
; Only OBJ_VX's high byte is set (the low byte stays): 8-bit store by Y doubled.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
WalkByWorkE0A9E:
.a8
.i8
    CLY_KEEP
    CALL FacePlayerPlayList0A9E
    bcc @at0
    ldy OBJ_WORK_E,x
    lda WalkByWorkE0A9ESpeeds,y
    pha
    txa
    asl a
    tay
    pla
    sta OBJ_VX+1,y
    CALL VecApplyVelocityX
@at0:
    rts

; @original StopAtLedgeOrWall0A9E 71:C9E9
; WHAT IT DOES: Probes the floor (height 8): with floor under all three points and no wall, counts OBJ_WORK_D down
; and at 0 restarts the animation in state 4; off a ledge or at a wall restarts it in state 5, substate 0 (Stage
; 06's overlay).
; HOW: ProbeTerrain with 9, then with $22; an AND of the three TileHit bytes; DEC, stores.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
StopAtLedgeOrWall0A9E:
.a8
.i8
    lda #$08
    sta <SpriteFlipMask
    lda #$09
    CALL VecProbeTerrain
    lda TileHit
    and TileHit+1
    and TileHit+2
    and #$01
    beq @at0
    lda #$08
    sta <SpriteFlipMask
    lda #$22
    CALL VecProbeTerrain
    and #$02
    beq @at1
@at0:
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    stz OBJ_SUBSTATE,x
    lda #$05
    sta OBJ_STATE,x
    rts
@at1:
    dec OBJ_WORK_D,x
    bne @at2
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$04
    sta OBJ_STATE,x
@at2:
    rts

; @original BackAwayUntilFar0A9E 71:CA2C
; WHAT IT DOES: Walks away from the player (OBJ_WORK_E the other side); $6C pixels or more away it goes to state 2;
; then checks the ground ahead (Stage 06's overlay).
; HOW: WalkByWorkE0A9E, SideOfPlayer, EOR, DistanceXToPlayer, a store, then $C9E9.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
BackAwayUntilFar0A9E:
.a8
.i8
    jsr WalkByWorkE0A9E
    CALL VecSideOfPlayer
    and #$01
    eor #$01
    sta OBJ_WORK_E,x
    CALL VecDistanceXToPlayer
    cmp #$6C
    bcc @at0
    lda #$02
    sta OBJ_STATE,x
@at0:
    jmp StopAtLedgeOrWall0A9E

; @original AttackListSpawn2D0A9E 71:CA48
; WHAT IT DOES: Faces the player and plays frame list 2; at a new step on frame $59 (with X and Y high bytes 0)
; starts a kind $2D in a free slot from $30; when the list ends, or a step begins with a high byte set, restarts
; the animation in state 3 and takes the next of four waits for OBJ_WORK_D by OBJ_START_ARG (Stage 06's overlay).
; HOW: FacePlayerPlayList0A9E with Y 2, FindFreeSlotFrom30, StartObjectAtPlace; INC OBJ_WORK_F, whose low two bits
; plus four times OBJ_START_ARG index the table.
; PORT: the words of a slot are 16-bit where the original carries or sets both bytes, else 8-bit (the slot doubled in an index register); routines of other files by CALL and JUMP.
; The high bytes of OBJ_X and OBJ_Y are tested together for zero: 8-bit reads by Y doubled.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
AttackListSpawn2D0A9E:
.a8
.i8
    ldy #$02
    CALL FacePlayerPlayList0A9E
    beq @at0
    bcc @at1
    txa
    asl a
    tay
    lda OBJ_X+1,y
    ora OBJ_Y+1,y
    bne @at0
    lda OBJ_FRAME,x
    cmp #$59
    bne @at1
    CALL VecFindFreeSlotFrom30
    bcc @at1
    lda #$2D
    JUMP VecStartObjectAtPlace
@at0:
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$03
    sta OBJ_STATE,x
    inc OBJ_WORK_F,x
    lda OBJ_START_ARG,x
    asl a
    asl a
    sta <zTemp00
    lda OBJ_WORK_F,x
    and #$03
    clc
    adc <zTemp00
    tay
    lda AttackListSpawn2D0A9EWaits,y
    sta OBJ_WORK_D,x
@at1:
    rts

; @original RunBySubstate0A9E_297 71:CA97
; WHAT IT DOES: Runs the handler of the object's substate (Stage 06's overlay).
; HOW: A jump table by the substate.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
RunBySubstate0A9E_297:
.a8
.i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
.a16
    lda RunBySubstate0A9E_297Handlers,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)

; @original JumpAfterList0A9E 71:CAAF
; WHAT IT DOES: Faces the player and plays frame list 4; when it ends, jumps: with OBJ_START_ARG set toward the
; screen's middle (by bit 7 of its X), else the way of OBJ_WORK_E reversed one time in four; X speed $FE or $02, Y
; speed $FD00, then the next substate (Stage 06's overlay).
; HOW: FacePlayerPlayList0A9E with Y 4; a ROL of X low or PlayerDistanceSum's low two bits; zHitSlot the side; a
; table read, stores.
; PORT: the words of a slot are 16-bit where the original carries or sets both bytes, else 8-bit (the slot doubled in an index register); routines of other files by CALL and JUMP.
; OBJ_X's low byte is rotated for its bit 7 (8-bit); OBJ_VX = the table byte as its high byte (XBA, low byte 0) and OBJ_VY = $FD00 are 16-bit stores (X doubled, pushed and pulled back).
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
JumpAfterList0A9E:
.a8
.i8
    ldy #$04
    CALL FacePlayerPlayList0A9E
    bne @at0
    lda OBJ_START_ARG,x
    beq @at1
    txa
    asl a
    tay
    lda OBJ_X,y
    rol a
    rol a
    and #$01
    eor #$01
    sta <zBurstCount
    bra @at2
@at1:
    ldy OBJ_WORK_E,x
    sty <zBurstCount
    CALL VecPlayerDistanceSum
    and #$03
    bne @at2
    lda <zBurstCount
    eor #$01
    sta <zBurstCount
@at2:
    ldy <zBurstCount
    lda JumpAfterList0A9ESpeeds,y
    xba
    lda #$00
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    sta OBJ_VX,x
    lda #$FD00
    sta OBJ_VY,x
    sep #$20
.a8
    plx
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original ListThenState3_0A9E 71:CB04
; WHAT IT DOES: Faces the player and plays frame list 6; when it ends restarts the animation in state 3, substate 0
; (Stage 06's overlay).
; HOW: FacePlayerPlayList0A9E with Y 6, stores.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
ListThenState3_0A9E:
.a8
.i8
    ldy #$06
    CALL FacePlayerPlayList0A9E
    bne @at0
    lda #$03
    sta OBJ_STATE,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    stz OBJ_SUBSTATE,x
@at0:
    rts

; @original RunBySubstate0A9E_684 71:CE84
; WHAT IT DOES: Runs the handler of the object's substate (Stage 06's overlay).
; HOW: A jump table by the substate.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
RunBySubstate0A9E_684:
.a8
.i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
.a16
    lda RunBySubstate0A9E_684Handlers,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)

; @original RunByState0A9F_010 71:D010
; WHAT IT DOES: Runs the handler of the object's state (Stage 06's overlay).
; HOW: A jump table by the state.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
RunByState0A9F_010:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda RunByState0A9F_010Handlers,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)

; @original ByStateThenFollow0A9F 71:D0F0
; WHAT IT DOES: Runs the handler of the object's state, then takes the Y of the slot in OBJ_WORK_F, removed once
; that slot is in state 4 (Stage 06's overlay).
; HOW: RunByState0A9F_0F6, then a tail into FollowParentYOrClear0A9F.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
ByStateThenFollow0A9F:
.a8
.i8
    jsr RunByState0A9F_0F6
    JUMP FollowParentYOrClear0A9F

; @original RunByState0A9F_0F6 71:D0F6
; WHAT IT DOES: Runs the handler of the object's state (Stage 06's overlay).
; HOW: A jump table by the state.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
RunByState0A9F_0F6:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda RunByState0A9F_0F6Handlers,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)

; @original CountThenArm0A9F 71:D145
; WHAT IT DOES: Counts OBJ_WORK_E down; at 0 plays sound $26, sets OBJ_WORK_E $40 and OBJ_HITBOX_ON 2 and steps the
; state on (Stage 06's overlay).
; HOW: DEC, SoundCommand, stores, INC.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
CountThenArm0A9F:
.a8
.i8
    dec OBJ_WORK_E,x
    bne @at0
    lda #$26
    CALL VecSoundCommand
    lda #$40
    sta OBJ_WORK_E,x
    lda #$02
    sta OBJ_HITBOX_ON,x
    inc OBJ_STATE,x
@at0:
    rts

; @original CarryChecksThenByState0A9F 71:D223
; WHAT IT DOES: Steps OBJ_WORK_G on, carries the slot in OBJ_WORK_E, picks a new OBJ_WORK_D now and then, drops on
; a light hit, then runs the handler of its state (Stage 06's overlay).
; HOW: INC, CarrySlotInWorkE0A9F, RandomWorkDOnZeroG0A9F, LightHitDropThenState4_0A9F, a jump table by the state.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
CarryChecksThenByState0A9F:
.a8
.i8
    inc OBJ_WORK_G,x
    CALL CarrySlotInWorkE0A9F
    CALL RandomWorkDOnZeroG0A9F
    jsr LightHitDropThenState4_0A9F
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda CarryChecksThenByState0A9FHandlers,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)

; @original LightHitDropThenState4_0A9F 71:D2D0
; WHAT IT DOES: Hit lightly (OBJ_HIT_TAKEN 1 to 4) in a state below 4: starts its drop, restarts the animation and
; goes to state 4 with OBJ_WORK_F one of four values picked at random (Stage 06's overlay).
; HOW: Compares, SpawnDropByField93_0A9F, PlayerDistanceSum's low two bits index a table, stores.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
LightHitDropThenState4_0A9F:
.a8
.i8
    lda OBJ_HIT_TAKEN,x
    beq @at0
    cmp #$05
    bcs @at0
    lda OBJ_STATE,x
    cmp #$04
    bcs @at0
    CALL SpawnDropByField93_0A9F
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    CALL VecPlayerDistanceSum
    and #$03
    tay
    lda LightHitDropThenState4_0A9FValues,y
    sta OBJ_WORK_F,x
    lda #$04
    sta OBJ_STATE,x
@at0:
    rts

; @original LoadRecordAndEvent0A9F 71:D331
; WHAT IT DOES: Loads the object's record and records its event (Stage 06's overlay).
; HOW: LoadObjectRecord, then a tail into RecordObjectEvent.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
LoadRecordAndEvent0A9F:
.a8
.i8
    CALL VecLoadObjectRecord
    JUMP VecRecordObjectEvent

; @original RunBySubstate0A9F_49A 71:D49A
; WHAT IT DOES: Runs the handler of the object's substate (Stage 06's overlay).
; HOW: A jump table by the substate.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
RunBySubstate0A9F_49A:
.a8
.i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
.a16
    lda RunBySubstate0A9F_49AHandlers,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)

; @original ChecksThenByState0A9F 71:D54C
; WHAT IT DOES: Steps OBJ_WORK_I on, faces the player every 16 frames, staggers or goes to state 8 when hit, sets
; the hit box by frame, then runs the handler of its state (Stage 06's overlay).
; HOW: INC, FacePlayerEvery16_0A9F, StaggerWhenHit0A9F, State8WhenHit0A9F, HitBoxByFrame0A9F_5F4, a jump table by
; the state.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
ChecksThenByState0A9F:
.a8
.i8
    inc OBJ_WORK_I,x
    CALL FacePlayerEvery16_0A9F
    CALL StaggerWhenHit0A9F
    CALL State8WhenHit0A9F
    CALL HitBoxByFrame0A9F_5F4
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda ChecksThenByState0A9FHandlers,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)

; @original AdvanceUntilClose0A9F 71:D693
; WHAT IT DOES: Moves the way it faces, bouncing at walls; closer to the player than $30 pixels it goes to state 5,
; otherwise it counts toward state 6 (Stage 06's overlay).
; HOW: BounceByListStep0A9F, OBJ_WORK_F from the facing, DistanceXToPlayer, a store or $D6D9.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
AdvanceUntilClose0A9F:
.a8
.i8
    CALL BounceByListStep0A9F
    lda OBJ_FACING_LEFT,x
    sta OBJ_WORK_F,x
    CALL VecDistanceXToPlayer
    cmp #$30
    bcc @at0
    jmp CountToState6_0A9F
@at0:
    lda #$05
    sta OBJ_STATE,x
    rts

; @original CountToState6_0A9F 71:D6D9
; WHAT IT DOES: Counts OBJ_WORK_E down; at 0 goes to state 6, substate 0 (Stage 06's overlay).
; HOW: DEC or two stores.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
CountToState6_0A9F:
.a8
.i8
    lda OBJ_WORK_E,x
    beq @at0
    dec OBJ_WORK_E,x
    rts
@at0:
    lda #$06
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    rts

; @original BackOffUntilFar0A9F 71:D6EB
; WHAT IT DOES: Moves against the way it faces, bouncing at walls; $50 pixels or more from the player it goes to
; state 4, otherwise it counts toward state 6 (Stage 06's overlay).
; HOW: BounceByListStep0A9F, OBJ_WORK_F the facing reversed, DistanceXToPlayer, a store or $D6D9.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
BackOffUntilFar0A9F:
.a8
.i8
    CALL BounceByListStep0A9F
    lda OBJ_FACING_LEFT,x
    eor #$01
    sta OBJ_WORK_F,x
    CALL VecDistanceXToPlayer
    cmp #$50
    bcs @at0
    jmp CountToState6_0A9F
@at0:
    lda #$04
    sta OBJ_STATE,x
    rts

; @original RunBySubstate0A9F_706 71:D706
; WHAT IT DOES: Runs the handler of the object's substate (Stage 06's overlay).
; HOW: A jump table by the substate.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
RunBySubstate0A9F_706:
.a8
.i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
.a16
    lda RunBySubstate0A9F_706Handlers,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)

; @original LungeOnFramesB7_0A9F 71:D7BA
; WHAT IT DOES: Plays the frame list at $D7E1; on frames $B7 to $BA it takes the X speed of its facing ($0C or $F4)
; and moves, bouncing at walls; when the list ends it starts the next round in state 4 (Stage 06's overlay).
; HOW: StepObjectFrames, compares of the frame, a table read by the facing, BounceAtWallsHeightF0A9F,
; NextRoundToState4_0A9F.
; PORT: the words of a slot are 16-bit where the original carries or sets both bytes, else 8-bit (the slot doubled in an index register); routines of other files by CALL and JUMP; a branch to another file as the opposite branch round a JUMP.
; Only OBJ_VX's high byte is set (the low byte stays): 8-bit store by Y doubled.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
LungeOnFramesB7_0A9F:
.a8
.i8
    rep #$20
.a16
    lda #.loword(ListD7E1_s6)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    bne @sk1
    JUMP NextRoundToState4_0A9F
@sk1:
    bcc @at0
    lda OBJ_FRAME,x
    cmp #$B7
    bcc @at0
    cmp #$BB
    bcs @at0
    ldy OBJ_FACING_LEFT,x
    lda LungeOnFramesB7_0A9FSpeeds,y
    pha
    txa
    asl a
    tay
    pla
    sta OBJ_VX+1,y
    CALL BounceAtWallsHeightF0A9F
@at0:
    rts

; @original RunByState0AA0 71:DA98
; WHAT IT DOES: Runs the handler of the object's state; states 0 and 2 are LoadObjectRecord itself (Stage 06's
; overlay).
; HOW: A jump table by the state.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
RunByState0AA0:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda RunByState0AA0Handlers,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)

; @entry BecomeKind9BAndStop0A9A_B370 70:B370
; The disassembly has no routine at this address: it is the handler RunByState0A9AHandlers names for its state 3, nine bytes
; before RunByState0A9B_379 (the original's LDA #$9B, STA OBJ_KIND,X, STZ OBJ_STATE,X, RTS).
; WHAT IT DOES: Turns the object into kind $9B in state 0.
; HOW: Two stores.
; Entry: X the object. Exit: A $9B; X and Y kept.
BecomeKind9BAndStop0A9A_B370:
.a8
.i8
    lda #$9B
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    rts

; @entry PlayerInState2Check0A9B_B653 70:B653
; The disassembly has no routine at this address: it follows LightHitCheckByArg0A9B and is the check its table
; LightHitCheckByArg0A9BChecks holds for OBJ_START_ARG 0 (the original's LDA OBJ_STATE of slot 0, CMP #$02, BEQ, CLC, RTS,
; SEC, RTS).
; WHAT IT DOES: Says whether the player (slot 0) is in state 2.
; HOW: A compare of OBJ_STATE.
; Entry: nothing. Exit: C set when OBJ_STATE of slot 0 is 2, else clear; A that state; N and Z from the compare; X, Y kept.
PlayerInState2Check0A9B_B653:
.a8
.i8
    lda OBJ_STATE
    cmp #$02
    beq @yes
    clc
    rts
@yes:
    sec
    rts

; @entry ReturnOnly0AA0_DB93 71:DB93
; The disassembly has no routine at this address: the one RTS between the speed table of BounceToRest0AA0 and
; WipeVramBlocks0AA0, which RunByState0AA0Handlers names for its last state.
; WHAT IT DOES: Nothing: the state has no handler.
; Entry: anything. Exit: everything kept.
ReturnOnly0AA0_DB93:
.a8
.i8
    rts

