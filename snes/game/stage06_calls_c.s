; stage06_calls_c: asm/rondo/object/stage06_calls_c.s converted for the SA-1 (every routine of the original).
; Conventions: snes/game/CONVENTIONS.md and snes/game/player_input.s's head. Frame lists and tables the routines read are the
; overlay's own bytes, read from the disc at build time by the `; @disc` lines below (the lists are the pointers StepObjectFrames takes).

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"

.export StepSlots54And55ThenMask0A8F, MaskVramRowsByLevel0A8F, SpawnKind2AWhenRoom0A9A
.export PlaceAndStartSixKind2B0A9A, LoadAndArmLastPart0A9A, FollowPrevThenMove0A9B, MoveByDirectionFrame0A9B
.export TurnAndDropAtPlayer0A9B, BecomeKind2CInY0A9B, SoundWhenSlot29Low0A9B, SetLevelYSteps0A9B
.export LoadFrameByArg0A9B, RecordThenSpeedByArg0A9B, ContactWhilePlayerMovesY0A9B, ContactThenCountDown0A9B
.export PlayListByWorkE0A9B, KnockBackAndBurst0A9B, LoadBoxAndWaitByArg0A9B, FrameAndWaitByArg0A9B
.export RiseThenBecomeKind0A9B, BreakAfterFiveHits0A9B, PlayFixedList0A9B, FreeSlotFrom38_0A9B
.export ArcAndShedKind9B0A9B, SteerAroundSlotPoint0A9C, FlipPlayerBySide0A9C, LoadAndLockScroll0A9C
.export JustReturn0A9C, WaitForFifthHit0A9C, StartKindInYGuarded0A9C, StepStateOn0A9C, SpawnNextKind0A9C
.export PlayListSoundThenSpawn0A9C, StartRandomKind0A9C, BreakIntoArgKind0A9C, TurnOnFifthHit0A9C
.export RandomMinusOneToOne0A9C, SoundOnce0A9C, ReturnAfterSound0A9C, RandomMinusTwoToTwo0A9C
.export EnterFromScreenEdge0A9D, BobAlongCosine0A9D, FlipThenRunState0A9D, LoadThenStateByArg0A9D
.export PlayFaceUntilNear0A9D, MoveUntilFarAndPast0A9D, ChooseByPlayerDistance0A9D, PickWorkDByChance0A9E
.export ClearWorkD0A9E, PickWorkDByChanceAndFacing0A9E, SetWorkD1_0A9E, SetWorkD2_0A9E, SetWorkD3_0A9E
.export FallFrameThenLand0A9E, HitCheckThenRunState0A9E, State6WhenHitBit7_0A9E, LandThenStateOn0A9E
.export FacePlayerPlayList0A9E, LandThenSubstateOn0A9E, BurstIntoSixKind2E0A9E, LeapTowardPlayer0A9E
.export FlyListWithGravity0A9E, FlyThenBecomeKind9B0A9E, RunStateUnlessSlowed0A9E, ContactBox14By20_0A9E
.export State4WhenHitBit7_0A9E, SkipFrameWhenSlowed0A9E, PlayAlternateListThenState1_0A9E, PickMoveAtRandom0A9E
.export ThrowKindByWorkI0A9E, PlayListByWorkIJ0A9E, StandInState1_0A9E, RenumberKind30ThenClear0A9E
.export SetFlightAndSpawnKind33_0A9F, WaitThenArmFollowY0A9F, FollowParentYOrClear0A9F, PlayListMoveFall0A9F
.export MoveAndSpawnKind33_0A9F, PlayBoxedListThenClear0A9F, TimedListFollowParent0A9F, CarrySlotInWorkE0A9F
.export RandomWorkDOnZeroG0A9F, SpawnDropByField93_0A9F, LandThenStateOn0A9F, PlayFaceThenWalk0A9F
.export WalkUntilEdge0A9F, JumpAtRandomThenLand0A9F, PlayListUntilLanded0A9F, WalkRightCounted0A9F
.export PlayListThenRise0A9F_4B2, FlyListThenSpawnKind35_0A9F, PlayListMoveYClear0A9F, MoveYClearAtFE0A9F
.export StartHighThenRise0A9F, FacePlayerEvery16_0A9F, State8WhenHit0A9F, StartPartsHoldDoors0A9F
.export StateOnWhenNear60_0A9F, PlayListThenRise0A9F_652, LandSoundArm0A9F, BounceByListStep0A9F
.export BounceAtWallsHeightF0A9F, JustReturn0A9F, ThrowKind38AtFrameC3_0A9F, NextRoundToState4_0A9F
.export SoundA5ThenSubstateOn0A9F, LeapByFacingWithSound0A9F, WaitFallLand0AA0, PlayListThenNextRound0AA0
.export QuarterWorkEThenState5_0AA0, LandThenWipe0AA0, WipeStepThenOpenDoors0AA0, HopTowardPlayer0AA0
.export FlyListWithGravity0AA0, FollowKind36HitBox0AA0, FollowTwoBackOrHandOff0AA0, BounceToRest0AA0
.export WipeVramBlocks0AA0, WipeMaskForStep0AA0, WipeVramBlock0AA0, HitCheckThenRunState0AA0
.export PlayListThenArm0AA0, TurnTowardPlayerSpeedUp0AA0, BackAwayFromPlayer0AA0

.segment "CODE"
.a8
.i8

; @disc load stage 6
; @disc bytes StepSlots54And55ThenMask0A8FSpeeds 6B:9049 1
; @disc bytes StepSlots54And55ThenMask0A8FCounts 6B:904F 7
; @disc bytes MaskVramRowsByLevel0A8FRuns 6B:9056 16
; @disc bytes SkipFrameWhenSlowed0A9EPattern 70:A146 32
; @disc bytes SkipFrameWhenSlowed0A9EPattern2 70:A166 260
; @disc bytes PlaceAndStartSixKind2B0A9APlaces 70:AF74 32
; @disc bytes LoadAndArmLastPart0A9AWorkJ 70:AFF5 4
; @disc bytes MoveByDirectionFrame0A9BRound 70:B0B5 2
; @disc bytes TurnAndDropAtPlayer0A9BSpeeds 70:B0D6 2
; @disc bytes MoveByDirectionFrame0A9BSpeedsHi 70:B0D8 256
; @disc bytes MoveByDirectionFrame0A9BSpeedsLo 70:B1D8 256
; @disc bytes SetLevelYSteps0A9BValues 70:B3C8 8
; @disc bytes RecordThenSpeedByArg0A9BSpeeds 70:B411 2
; @disc ptrs PlayListByWorkE0A9BLists 70:B489 2
; @disc bytes ListB48D_s6 70:B48D 67
; @disc bytes FrameAndWaitByArg0A9BValues 70:B554 2
; @disc bytes LoadBoxAndWaitByArg0A9BWaits 70:B556 1
; @disc bytes RiseThenBecomeKind0A9BKinds 70:B557 1
; @disc bytes LoadBoxAndWaitByArg0A9BBoxes 70:B558 4
; @disc bytes ListB7B8_s6 70:B7B8 6
; @disc bytes ArcAndShedKind9B0A9BFrames 70:B80F 3
; @disc bytes ArcAndShedKind9B0A9BSpeedsX 70:B812 6
; @disc bytes ArcAndShedKind9B0A9BSpeedsY 70:B818 6
; @disc bytes ListB94B_s6 70:B94B 6
; @disc bytes SteerAroundSlotPoint0A9COffsets 70:B950 64
; @disc bytes FlipPlayerBySide0A9CFlips 70:B9A8 2
; @disc bytes StartRandomKind0A9CKinds 70:BA54 28
; @disc bytes ListBAB4_s6 70:BAB4 12
; @disc bytes ListC6EF_s6 71:C6EF 6
; @disc code FlipThenRunState0A9DStates 71:C72B 6 pick=C76D:LoadThenStateByArg0A9D,C79E:PlayFaceUntilNear0A9D,C7C3:MoveUntilFarAndPast0A9D,C7EC:FacePlayerThenChoose0A9D,C87E:SetSpeedByFacingAndStep0A9E,C8D5:FallFrameThenLand0A9E
; @disc bytes ListC7BE_s6 71:C7BE 6
; @disc bytes ChooseByPlayerDistance0A9DChoices 71:C824 16
; @disc code ChooseByPlayerDistance0A9DRoutines 71:C834 3 pick=C83A:PickWorkDByChance0A9E,C84F:PickWorkDByChanceAndFacing0A9E,C878:SetWorkD4_0A9E
; @disc bytes FallFrameThenLand0A9EFrames 71:C8F3 2
; @disc code HitCheckThenRunState0A9EStates 71:C90A 7 pick=C925:LoadWaitAndClearWork0A9E,C934:LandThenStateOn0A9E,C93F:ApproachUntilNear0A9E,CA2C:BackAwayUntilFar0A9E,CA48:AttackListSpawn2D0A9E,CA97:RunBySubstate0A9E_297,CB1A:BurstIntoSixKind2E0A9E
; @disc ptrs FacePlayerPlayList0A9ELists 71:C983 4
; @disc bytes ListC98B_s6 71:C98B 47
; @disc bytes ListC9A5_s6 71:C9A5 10
; @disc bytes ListC9B9_s6 71:C9B9 10
; @disc bytes ListC9CB_s6 71:C9CB 25
; @disc bytes ListC9E3_s6 71:C9E3 7
; @disc bytes BurstIntoSixKind2E0A9EParts 71:CB65 48
; @disc bytes LeapTowardPlayer0A9ESpeeds 71:CBD0 16
; @disc ptrs FlyThenBecomeKind9B0A9ELists 71:CC38 4
; @disc code RunStateUnlessSlowed0A9EStates 71:CC64 5 pick=CD3F:StartKnifeThrower,CDEE:CountBothWaits,CE4F:PlayAlternateListThenState1_0A9E,CE84:RunBySubstate0A9E_684,CFAB:RenumberKind30ThenClear0A9E
; @disc ptrs PlayAlternateListThenState1_0A9ELists 71:CE6E 2
; @disc bytes ListCE72_s6 71:CE72 19
; @disc bytes PickMoveAtRandom0A9EMoves 71:CEE6 16
; @disc bytes PickMoveAtRandom0A9EWorkK 71:CEF6 12
; @disc bytes PickMoveAtRandom0A9EWorkJ 71:CF02 2
; @disc bytes ThrowKindByWorkI0A9EKinds 71:CF46 3
; @disc ptrs PlayListByWorkIJ0A9ELists 71:CF65 6
; @disc bytes ListCF71_s6 71:CF71 21
; @disc bytes ListCF7B_s6 71:CF7B 6
; @disc ptrs RenumberKind30ThenClear0A9ELists 71:CFF6 2
; @disc bytes ListCFFA_s6 71:CFFA 23
; @disc bytes SetFlightAndSpawnKind33_0A9FSpeeds 71:D075 16
; @disc ptrs PlayListMoveFall0A9FLists 71:D0E2 2
; @disc bytes ListD0E6_s6 71:D0E6 11
; @disc bytes MoveAndSpawnKind33_0A9FSpeeds 71:D143 2
; @disc bytes ListD174_s6 71:D174 36
; @disc ptrs TimedListFollowParent0A9FLists 71:D209 2
; @disc bytes ListD20D_s6 71:D20D 23
; @disc bytes CarrySlotInWorkE0A9FOffsets 71:D2A0 32
; @disc bytes SpawnDropByField93_0A9FKinds 71:D328 9
; @disc bytes WalkRightCounted0A9FSpeeds 71:D3AC 24
; @disc bytes JumpAtRandomThenLand0A9FSpeeds 71:D3FA 16
; @disc bytes ListD42F_s6 71:D42F 8
; @disc bytes ListD493_s6 71:D493 8
; @disc bytes ListD51F_s6 71:D51F 24
; @disc bytes ListD531_s6 71:D531 6
; @disc bytes FacePlayerEvery16_0A9FStates 71:D597 16
; @disc bytes ListD66B_s6 71:D66B 20
; @disc bytes BounceByListStep0A9FSpeeds 71:D6CA 16
; @disc bytes ListD77C_s6 71:D77C 18
; @disc bytes NextRoundToState4_0A9FWaits 71:D7AD 4
; @disc bytes LeapByFacingWithSound0A9FSpeeds 71:D820 2
; @disc bytes ListD870_s6 71:D870 22
; @disc bytes ListD896_s6 71:D896 38
; @disc bytes ListD8E6_s6 71:D8E6 8
; @disc bytes ListD90D_s6 71:D90D 26
; @disc bytes HopTowardPlayer0AA0FirstSpeeds 71:D97F 2
; @disc bytes HopTowardPlayer0AA0Speeds 71:D981 16
; @disc bytes ListD9A2_s6 71:D9A2 26
; @disc bytes FollowKind36HitBox0AA0Boxes 71:DA18 128
; @disc bytes FollowTwoBackOrHandOff0AA0Offsets 71:DB17 64
; @disc bytes BounceToRest0AA0Speeds 71:DB85 15
; @disc bytes WipeVramBlock0AA0Addresses 71:DBDF 20
; @disc code HitCheckThenRunState0AA0States 71:DCD2 5 pick=40D2:VecLoadObjectRecord,DCF3:StateOnAtColumn0AA0,DD06:PlayListThenArm0AA0,DD2D:TurnTowardPlayerSpeedUp0AA0,DD92:BackAwayFromPlayer0AA0
; @disc bytes ListDD22_s6 71:DD22 12
; @disc bytes ListDD89_s6 71:DD89 10
WalkUntilEdge0A9FSpeeds = WalkRightCounted0A9FSpeeds

; @original StepSlots54And55ThenMask0A8F 6B:9002
; WHAT IT DOES: Drives slots $54 and $55: moves $55 by its Y speed; counts $54's OBJ_WORK_E down and on zero steps
; its OBJ_WORK_D on, taking a new X speed and count from two tables; moves $54 by its X speed; while $55's
; OBJ_WORK_D is 6, copies $55's OBJ_WORK_E into $54's OBJ_WORK_F (clearing $54's frame at $1F); once $54's
; OBJ_WORK_D is 6, goes on into the VRAM mask with $54's OBJ_WORK_F (Stage 06's $8000 overlay).
; HOW: Fixed slots; a DEC and two table reads by the step; the mask by a fall into $9066. The new speed (table byte shifted right across the word: one 16-bit lsr of byte*256) is one 16-bit store.
; PORT: routines of other files by CALL and JUMP.
; Entry: nothing in the registers. Exit: A, X, Y and the flags as its last instruction or call left them.
StepSlots54And55ThenMask0A8F:
.a8
.i8
    lda BossGaugeEnding
    cmp #$06
    bne @at0
    lda OBJ_WORK_E+85
    cmp #$1F
    bne @at1
    stz OBJ_FRAME+84
@at1:
    sta OBJ_WORK_F+84
@at0:
    ldx #$55
    CALL VecApplyVelocityY
    dec OBJ_WORK_E+84
    bne @at2
    inc OBJ_WORK_D+84
    ldy OBJ_WORK_D+84
    lda StepSlots54And55ThenMask0A8FSpeeds,y
    xba
    lda #$00
    rep #$20
    .a16
    lsr a
    sta OBJ_VX+168
    sep #$20
    .a8
    lda StepSlots54And55ThenMask0A8FCounts,y
    sta OBJ_WORK_E+84
@at2:
    ldx #$54
    CALL VecApplyVelocityX
    lda OBJ_WORK_D+84
    cmp #$06
    beq @at3
    rts
@at3:
    lda OBJ_WORK_F+84
    bra MaskVramRowsByLevel0A8F

; @original MaskVramRowsByLevel0A8F 6B:9066
; WHAT IT DOES: From the level in A (folded down when $20 or more) sets the mask's depth (multiplier high, $10 less
; the low four bits) and picks one of four runs of VRAM rows; for each row takes a random number and masks the row
; (Stage 06's $8000 overlay).
; HOW: Bits 4-5 of the folded level pick the run r; its column count (SprFadeCols) in zTemp12, zTemp10 the index r * 8 into SprFadeSlotsRC; per column NextRandom and SprFadeCell on that cell with zTransposeRowsLeft rows (the original's MaskVramRowsRandom).
; PORT: routines of other files by CALL and JUMP.
; Entry: A the level. Exit: A, X, Y and the flags as its last instruction or call left them.
MaskVramRowsByLevel0A8F:
.a8
.i8
    sta <zTransposeRowsLeft
    cmp #$20
    bcc @at0
    and #$1F
    lsr a
    bcc @at1
    clc
    adc #$10
@at1:
    adc #$20
@at0:
    pha
    and #$0F
    sta <zTemp10
    lda #$10
    sec
    sbc <zTemp10
    sta <zTransposeRowsLeft
    pla
    lsr a
    lsr a
    and #$0C
    lsr a
    lsr a
    tax                             ; the run r (0-3)
    lda f:SprFadeCols,x
    sta <zTemp12                    ; the run's columns
    txa
    asl a
    asl a
    asl a
    sta <zTemp10                    ; r * 8: the index of its first slot in SprFadeSlotsRC
@at3:
    CALL VecNextRandom
    ldx <zTemp10
    lda f:SprFadeSlotsRC,x          ; the column's sprite cell (snes/native/sprites.s tables)
    ldx <zTransposeRowsLeft
    CALL SprFadeCell
    inc <zTemp10
    dec <zTemp12
    bne @at3
    rts

; @original SpawnKind2AWhenRoom0A9A 70:AEC4
; WHAT IT DOES: State 0 loads the record; then counts OBJ_WORK_D down and on zero looks for seven empty slots in a
; row at $10, $17 or $1E: with them, starts a kind $2A in the first and waits $A0 frames; without, waits $40 (Stage
; 06's overlay).
; HOW: A DEC; an OR of seven kinds per group; StartObjectAtPlace.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
SpawnKind2AWhenRoom0A9A:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    JUMP VecLoadObjectRecord
@at0:
    lda OBJ_WORK_D,x
    beq @at1
    dec OBJ_WORK_D,x
    rts
@at1:
    ldy #$10
@at3:
    lda OBJ_KIND,y
    ora OBJ_KIND+1,y
    ora OBJ_KIND+2,y
    ora OBJ_KIND+3,y
    ora OBJ_KIND+4,y
    ora OBJ_KIND+5,y
    ora OBJ_KIND+6,y
    beq @at2
    tya
    clc
    adc #$07
    tay
    cpy #$25
    bne @at3
    lda #$40
    sta OBJ_WORK_D,x
    rts
@at2:
    CALL VecClearObjectInY
    lda #$2A
    CALL VecStartObjectAtPlace
    lda #$A0
    sta OBJ_WORK_D,x
    rts

; @original PlaceAndStartSixKind2B0A9A 70:AF0B
; WHAT IT DOES: State 0 puts the object at one of eight places chosen by PlayerDistanceSum, drifts it with the
; scroll, starts six kind $2B objects in the next six slots (OBJ_WORK_F from the place's record, OBJ_WORK_D 0, 4 ..
; $14, OBJ_WORK_I 0 to 5) and loads its record; later it clears itself once the next slot no longer holds kind $2B
; (Stage 06's overlay).
; HOW: Four times the random's low three bits indexes four-byte records; a loop of six starts. OBJ_X's high byte is cleared first and its low byte stored alone (byte data); OBJ_Y is one 16-bit store of the record's two bytes (swapped with xba); X holds the doubled slot, restored.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
PlaceAndStartSixKind2B0A9A:
.a8
.i8
    lda OBJ_STATE,x
    beq @lb374
    jmp @at0
@lb374:
    txa
    asl a
    tay
    lda #$00
    sta OBJ_X+1,y
    CALL VecPlayerDistanceSum
    and #$07
    asl a
    asl a
    tay
    phx
    txa
    asl a
    tax
    lda PlaceAndStartSixKind2B0A9APlaces,y
    sta OBJ_X,x
    rep #$20
    .a16
    lda PlaceAndStartSixKind2B0A9APlaces+1,y
    xba
    sta OBJ_Y,x
    sep #$20
    .a8
    plx
    lda PlaceAndStartSixKind2B0A9APlaces+3,y
    sta <zTemp01
    CALL DriftWithScrollSpeed0A9A
    txa
    tay
    iny
    lda #$06
    sta <zTemp00
    stz <zTemp02
    stz <zTemp03
@at1:
    CALL VecClearObjectInY
    lda #$2B
    CALL VecStartObjectAtPlace
    lda <zTemp01
    sta OBJ_WORK_F,y
    lda <zTemp02
    sta OBJ_WORK_D,y
    lda <zTemp03
    sta OBJ_WORK_I,y
    iny
    lda <zTemp02
    clc
    adc #$04
    sta <zTemp02
    inc <zTemp03
    dec <zTemp00
    bne @at1
    CALL VecLoadObjectRecord
    rts
@at0:
    lda OBJ_KIND+1,x
    cmp #$2B
    beq @at2
    JUMP VecClearObject
@at2:
    rts

; @original LoadAndArmLastPart0A9A 70:AFD1
; WHAT IT DOES: Loads the record; the part with OBJ_WORK_I 5 also takes OBJ_WORK_J from a table by
; PlayerDistanceSum, its hit box on, hit reaction $44 and its hit status cleared (Stage 06's overlay).
; HOW: A compare, a table read by the random's low two bits, stores.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
LoadAndArmLastPart0A9A:
.a8
.i8
    CALL VecLoadObjectRecord
    lda OBJ_WORK_I,x
    cmp #$05
    bne @at0
    CALL VecPlayerDistanceSum
    and #$03
    tay
    lda LoadAndArmLastPart0A9AWorkJ,y
    sta OBJ_WORK_J,x
    lda #$02
    sta OBJ_HITBOX_ON,x
    lda #$44
    sta OBJ_HIT_REACTION,x
    stz OBJ_HIT_STATUS,x
@at0:
    rts

; @original FollowPrevThenMove0A9B 70:B04A
; WHAT IT DOES: Puts the object at the place of the slot before it, then moves it as its direction gives (Stage
; 06's overlay).
; HOW: CopyObjectPlaceBack from X - 1, then a fall into $B050.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
FollowPrevThenMove0A9B:
.a8
.i8
    txa
    tay
    dey
    CALL VecCopyObjectPlaceBack

; @original MoveByDirectionFrame0A9B 70:B050
; WHAT IT DOES: Part 5 (OBJ_WORK_I 5) turns and drops at the player instead; the others take X and Y speeds for the
; direction in OBJ_WORK_F (bit 7 reverses both), move, and show frame $70 plus the direction's top four bits (Stage
; 06's overlay).
; HOW: Twice OBJ_WORK_F indexes the high and low speed bytes; NegateVelocityX and Y; bit 6 picks the rounding
; added. OBJ_VX and OBJ_VY are 16-bit stores of the two table bytes built into a word (xba); X holds the doubled slot, restored.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
MoveByDirectionFrame0A9B:
.a8
.i8
    lda OBJ_WORK_I,x
    cmp #$05
    bne @lb473
    jmp TurnAndDropAtPlayer0A9B
@lb473:
    lda OBJ_WORK_F,x
    asl a
    bcs @at0
    tay
    phx
    txa
    asl a
    tax
    lda MoveByDirectionFrame0A9BSpeedsHi,y
    xba
    lda MoveByDirectionFrame0A9BSpeedsLo,y
    rep #$20
    .a16
    sta OBJ_VX,x
    sep #$20
    .a8
    lda MoveByDirectionFrame0A9BSpeedsHi+1,y
    xba
    lda MoveByDirectionFrame0A9BSpeedsLo+1,y
    rep #$20
    .a16
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    bra @at1
@at0:
    tay
    phx
    txa
    asl a
    tax
    lda MoveByDirectionFrame0A9BSpeedsHi,y
    xba
    lda MoveByDirectionFrame0A9BSpeedsLo,y
    rep #$20
    .a16
    sta OBJ_VX,x
    sep #$20
    .a8
    lda MoveByDirectionFrame0A9BSpeedsHi+1,y
    xba
    lda MoveByDirectionFrame0A9BSpeedsLo+1,y
    rep #$20
    .a16
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    CALL VecNegateVelocityX
    CALL VecNegateVelocityY
@at1:
    CALL VecApplyVelocity
    lda OBJ_WORK_F,x
    rol a
    rol a
    rol a
    and #$01
    tay
    lda OBJ_WORK_F,x
    clc
    adc MoveByDirectionFrame0A9BRound,y
    lsr a
    lsr a
    lsr a
    lsr a
    clc
    adc #$70
    sta OBJ_FRAME,x
    rts

; @original TurnAndDropAtPlayer0A9B 70:B0B7
; WHAT IT DOES: Shows frame $6B, faces the player, takes the X speed of that facing and a Y speed of $17 down, and
; moves (Stage 06's overlay).
; HOW: SideOfPlayer, a table read by the facing, ApplyVelocity. The high bytes of OBJ_VX and OBJ_VY alone are stored (byte data).
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
TurnAndDropAtPlayer0A9B:
.a8
.i8
    lda #$6B
    sta OBJ_FRAME,x
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
    ldy OBJ_FACING_LEFT,x
    lda TurnAndDropAtPlayer0A9BSpeeds,y
    xba
    txa
    asl a
    tay
    xba
    sta OBJ_VX+1,y
    lda #$17
    sta OBJ_VY+1,y
    CALL VecApplyVelocity
    rts

; @original BecomeKind2CInY0A9B 70:B327
; WHAT IT DOES: Starts a kind $2C in slot Y at the object's place (clearing it again if its X high byte is not 0)
; and removes the object (Stage 06's overlay).
; HOW: StartObjectAtPlace, a test, ClearObjectInY, ClearObject. OBJ_VY's high byte alone is stored and the new slot's X high byte alone tested (byte data); Y kept.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object; Y the slot for the new object. Exit: A, X, Y and the flags as its last instruction or call
; left them.
BecomeKind2CInY0A9B:
.a8
.i8
    lda #$2C
    CALL VecStartObjectAtPlace
    phy
    txa
    asl a
    tay
    lda #$FC
    sta OBJ_VY+1,y
    ply
    phx
    tya
    asl a
    tax
    lda OBJ_X+1,x
    plx
    ora #$00
    beq @at0
    CALL VecClearObjectInY
@at0:
    JUMP VecClearObject

; @original SoundWhenSlot29Low0A9B 70:B397
; WHAT IT DOES: Once slot $29's Y position is $00B0 or more, plays sound $4E and steps the state on (Stage 06's
; overlay).
; HOW: Two compares, SoundCommand, INC.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object; Y as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
SoundWhenSlot29Low0A9B:
.a8
.i8
    lda OBJ_Y+83
    bne @at0
    lda OBJ_Y+82
    cmp #$B0
    bcc @at0
    lda #$4E
    CALL VecSoundCommand
    inc OBJ_STATE,x
@at0:
    rts

; @original SetLevelYSteps0A9B 70:B3AC
; WHAT IT DOES: Sets the level's Y word (LEVELW) to the value of step OBJ_WORK_D and steps it on; at step 4 removes
; the object (Stage 06's overlay).
; HOW: A compare, twice the step indexes a word table. The level word RasterWaterWanted-LevelYHi is one 16-bit copy from the table.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
SetLevelYSteps0A9B:
.a8
.i8
    lda OBJ_WORK_D,x
    cmp #$04
    bne @at0
    JUMP VecClearObject
@at0:
    asl a
    tay
    rep #$20
    .a16
    lda SetLevelYSteps0A9BValues,y
    sta RasterWaterWanted
    sep #$20
    .a8
    inc OBJ_WORK_D,x
    rts

; @original LoadFrameByArg0A9B 70:B3E8
; WHAT IT DOES: Loads the record and shows frame 1 plus OBJ_START_ARG (Stage 06's overlay).
; HOW: LoadObjectRecord and an add.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
LoadFrameByArg0A9B:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$01
    clc
    adc OBJ_START_ARG,x
    sta OBJ_FRAME,x
    rts

; @original RecordThenSpeedByArg0A9B 70:B3F5
; WHAT IT DOES: With its X high byte 0 and slot $10 not holding kind $36, records the object's event, takes an X
; speed by OBJ_START_ARG and steps the state on (Stage 06's overlay).
; HOW: Two tests, RecordObjectEvent, a table read. OBJ_X's high byte alone is tested and OBJ_VX's high byte alone stored (byte data).
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
RecordThenSpeedByArg0A9B:
.a8
.i8
    txa
    asl a
    tay
    lda OBJ_X+1,y
    bne @at0
    lda OBJ_KIND+16
    cmp #$36
    beq @at0
    CALL VecRecordObjectEvent
    ldy OBJ_START_ARG,x
    lda RecordThenSpeedByArg0A9BSpeeds,y
    xba
    txa
    asl a
    tay
    xba
    sta OBJ_VX+1,y
    inc OBJ_STATE,x
@at0:
    rts

; @original ContactWhilePlayerMovesY0A9B 70:B433
; WHAT IT DOES: Sets sprite attribute $87; when the object touches the player while the player's Y speed is not 0,
; keeps the side the player is on in OBJ_WORK_E, sets OBJ_WORK_D 5 and steps the state on (Stage 06's overlay).
; HOW: ContactWithPlayer with a $1C by $1A box, a test of slot 0, SideOfPlayer.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
ContactWhilePlayerMovesY0A9B:
.a8
.i8
    lda #$87
    sta OBJ_SPRITE_ATTR,x
    lda #$1C
    sta <zTemp08
    lda #$1A
    sta <zTemp09
    CALL ContactWithPlayer
    bcc @at0
    lda OBJ_VY+1
    beq @at0
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_WORK_E,x
    lda #$05
    sta OBJ_WORK_D,x
    inc OBJ_STATE,x
@at0:
    rts

; @original ContactThenCountDown0A9B 70:B45B
; WHAT IT DOES: Lets the player touch the object, counts OBJ_WORK_D down and on zero steps the state on (Stage 06's
; overlay).
; HOW: ContactWithPlayer with a $1C by $1A box, DEC.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
ContactThenCountDown0A9B:
.a8
.i8
    lda #$1C
    sta <zTemp08
    lda #$1A
    sta <zTemp09
    CALL ContactWithPlayer
    dec OBJ_WORK_D,x
    bne @at0
    inc OBJ_STATE,x
@at0:
    rts

; @original PlayListByWorkE0A9B 70:B46F
; WHAT IT DOES: Plays the frame list OBJ_WORK_E chooses; when it ends, goes to state 1 (Stage 06's overlay).
; HOW: Twice OBJ_WORK_E indexes a word table of lists; StepObjectFrames.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
PlayListByWorkE0A9B:
.a8
.i8
    lda OBJ_WORK_E,x
    asl a
    tay
    rep #$20
    .a16
    lda PlayListByWorkE0A9BLists,y
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    lda #$01
    sta OBJ_STATE,x
@at0:
    rts

; @original KnockBackAndBurst0A9B 70:B52B
; WHAT IT DOES: Runs the wait-to-be-hit step; then, unless the object is kind $CE, gives it a speed of $0180 across
; and $FC80 up, plays sound $19 and starts a debris burst (Stage 06's overlay).
; HOW: StepReleaseOnHit, a compare of the kind, stores, SoundCommand, StartDebrisBurst with A 1. OBJ_VX = $0180 and OBJ_VY = $FC80 are 16-bit stores.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
KnockBackAndBurst0A9B:
.a8
.i8
    CALL StepReleaseOnHit
    lda OBJ_KIND,x
    cmp #$CE
    beq @at0
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$0180
    sta OBJ_VX,y
    lda #$FC80
    sta OBJ_VY,y
    sep #$20
    .a8
    lda #$19
    CALL VecSoundCommand
    lda #$01
    CALL StartDebrisBurst
@at0:
    rts

; @original LoadBoxAndWaitByArg0A9B 70:B578
; WHAT IT DOES: Loads the record, shows frame 5, and takes its hit box and a wait (into OBJ_WORK_D and OBJ_WORK_E)
; by OBJ_START_ARG (Stage 06's overlay).
; HOW: Twice OBJ_START_ARG indexes the box bytes; OBJ_START_ARG indexes the waits.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
LoadBoxAndWaitByArg0A9B:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$05
    sta OBJ_FRAME,x
    lda OBJ_START_ARG,x
    asl a
    tay
    lda LoadBoxAndWaitByArg0A9BBoxes,y
    sta OBJ_HITBOX_HALF_W,x
    lda LoadBoxAndWaitByArg0A9BBoxes+1,y
    sta OBJ_HITBOX_HALF_H,x
    lda LoadBoxAndWaitByArg0A9BBoxes+2,y
    sta OBJ_HITBOX_DX,x
    lda LoadBoxAndWaitByArg0A9BBoxes+3,y
    sta OBJ_HITBOX_DY,x
    ldy OBJ_START_ARG,x
    lda LoadBoxAndWaitByArg0A9BWaits,y
    sta OBJ_WORK_D,x
    sta OBJ_WORK_E,x
    rts

; @original FrameAndWaitByArg0A9B 70:B5EB
; WHAT IT DOES: Takes a frame and OBJ_WORK_E by OBJ_START_ARG, plays sound $3A and steps the substate on (Stage
; 06's overlay).
; HOW: Two table reads, SoundCommand, INC.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
FrameAndWaitByArg0A9B:
.a8
.i8
    ldy OBJ_START_ARG,x
    lda FrameAndWaitByArg0A9BValues,y
    sta OBJ_FRAME,x
    lda FrameAndWaitByArg0A9BValues+1,y
    sta OBJ_WORK_E,x
    lda #$3A
    CALL VecSoundCommand
    inc OBJ_SUBSTATE,x
    rts

; @original RiseThenBecomeKind0A9B 70:B603
; WHAT IT DOES: Moves the object up a pixel a frame while OBJ_WORK_E counts down; on zero records its event and
; turns it into the kind OBJ_START_ARG chooses, in state 0 with its hit box offsets and Y speed cleared (Stage 06's
; overlay).
; HOW: Two DECs, RecordObjectEvent, a table read, stores. OBJ_Y's low byte alone is counted down (byte data); OBJ_VY is cleared as one 16-bit store.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
RiseThenBecomeKind0A9B:
.a8
.i8
    txa
    asl a
    tay
    lda OBJ_Y,y
    dec a
    sta OBJ_Y,y
    dec OBJ_WORK_E,x
    bne @at0
    CALL VecRecordObjectEvent
    ldy OBJ_START_ARG,x
    lda RiseThenBecomeKind0A9BKinds,y
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    stz OBJ_HITBOX_DX,x
    stz OBJ_HITBOX_DY,x
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$0000
    sta OBJ_VY,y
    sep #$20
    .a8
@at0:
    rts

; @original BreakAfterFiveHits0A9B 70:B6E7
; WHAT IT DOES: State 0 loads the record with half height $10, sprite set 6 and frame $14; later, once hit 5 times
; or more, records its event, becomes kind $8B in state 0, plays sound $19 and starts a debris burst (Stage 06's
; overlay).
; HOW: A test of the state; a compare of OBJ_HIT_TAKEN; stores.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
BreakAfterFiveHits0A9B:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    lda #$10
    sta OBJ_HITBOX_HALF_H,x
    lda #$06
    sta OBJ_SPRITE_SET,x
    lda #$14
    sta OBJ_FRAME,x
    rts
@at0:
    lda OBJ_HIT_TAKEN,x
    cmp #$05
    bcc @at1
    CALL VecRecordObjectEvent
    lda #$8B
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    lda #$19
    CALL VecSoundCommand
    lda #$01
    CALL StartDebrisBurst
@at1:
    rts

; @original PlayFixedList0A9B 70:B738
; WHAT IT DOES: Plays the frame list at $B7B8 (Stage 06's overlay).
; HOW: StepObjectFrames.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
PlayFixedList0A9B:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(ListB7B8_s6)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    rts

; @original FreeSlotFrom38_0A9B 70:B7A5
; WHAT IT DOES: Finds the first empty slot from $38 to $3F and clears it (Stage 06's overlay).
; HOW: A search loop, ClearObjectInY.
; PORT: routines of other files by CALL and JUMP.
; Entry: nothing in the registers. Exit: C set with Y the slot found; C clear when none is empty.
FreeSlotFrom38_0A9B:
.a8
.i8
    ldy #$38
@at1:
    lda OBJ_KIND,y
    beq @at0
    iny
    cpy #$40
    bcc @at1
    clc
    rts
@at0:
    CALL VecClearObjectInY
    sec
    rts

; @original ArcAndShedKind9B0A9B 70:B7BD
; WHAT IT DOES: State 0 loads the record with sprite set 6 and the frame and X and Y speeds OBJ_WORK_D chooses;
; later moves it with gravity and every fourth frame starts a kind $9B (slot from $20) with sprite attribute $10
; (Stage 06's overlay).
; HOW: Table reads by OBJ_WORK_D and twice it; the moves; a test of zWaveCounter; FindFreeSlotFrom20. OBJ_VX and OBJ_VY are 16-bit copies from the tables.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object; Y as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
ArcAndShedKind9B0A9B:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    lda #$06
    sta OBJ_SPRITE_SET,x
    ldy OBJ_WORK_D,x
    lda ArcAndShedKind9B0A9BFrames,y
    sta OBJ_FRAME,x
    lda OBJ_WORK_D,x
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda ArcAndShedKind9B0A9BSpeedsX,y
    sta OBJ_VX,x
    lda ArcAndShedKind9B0A9BSpeedsY,y
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    rts
@at0:
    CALL VecApplyVelocityX
    CALL VecApplyVelocityY
    CALL VecApplyGravity
    TST_KEEP $03, {<zWaveCounter}
    bne @at1
    CALL VecFindFreeSlotFrom20
    bcc @at1
    lda #$9B
    CALL VecStartObjectAtPlace
    lda #$10
    sta OBJ_SPRITE_ATTR,y
@at1:
    rts

; @original SteerAroundSlotPoint0A9C 70:B81E
; WHAT IT DOES: State 0 sets sprite set 6 and OBJ_PACE bits 3-6. Later: waits for or finds its target, plays its
; list, faces the player, every $10 to $1F frames picks one of eight points around the slot in OBJ_START_ARG
; (another eight round the player when it is 0), moves at angle OBJ_WORK_D and speed OBJ_WORK_E:F, turns the angle
; $10 toward the point, and speeds up by $20 to $0410 while within $10 of it or slows by $20 (not below $50) when
; off (Stage 06's overlay).
; HOW: WaitForSlotThenFind0A9C, NextRandom, SetVelocityFromAngle, AngleToPoint from a table of offsets,
; TurnAngleToward, 16-bit adds. The point (the slot's X and Y plus the table's offsets) is two 16-bit adds into zTemp08-0B; X holds the doubled slot, restored.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
SteerAroundSlotPoint0A9C:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    lda #$06
    sta OBJ_SPRITE_SET,x
    lda #$78
    ora OBJ_PACE,x
    sta OBJ_PACE,x
    rts
@at0:
    CALL WaitForSlotThenFind0A9C
    rep #$20
    .a16
    lda #.loword(ListB94B_s6)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
    lda OBJ_WORK_H,x
    bne @at1
    CALL VecNextRandom
    and #$0F
    clc
    adc #$10
    sta OBJ_WORK_H,x
    CALL VecNextRandom
    and #$07
    sta OBJ_WORK_G,x
@at1:
    dec OBJ_WORK_H,x
    lda OBJ_WORK_F,x
    sta <zTemp00
    lda OBJ_WORK_E,x
    sta <zTemp01
    lda OBJ_WORK_D,x
    CALL VecSetVelocityFromAngle
    CALL VecApplyVelocity
    lda OBJ_WORK_G,x
    TST_KEEP $FF, {OBJ_START_ARG,x}
    bne @at2
    clc
    adc #$08
@at2:
    asl a
    asl a
    tay
    lda OBJ_START_ARG,x
    phx
    asl a
    tax
    rep #$20
    .a16
    clc
    lda OBJ_X,x
    adc SteerAroundSlotPoint0A9COffsets,y
    sta <zTemp08
    clc
    lda OBJ_Y,x
    adc SteerAroundSlotPoint0A9COffsets+2,y
    sta <zTemp0A
    sep #$20
    .a8
    plx
    CALL VecAngleToPoint
    sta <zTemp02
    lda #$10
    sta <zTemp00
    lda OBJ_WORK_D,x
    sta <zTemp01
    CALL VecTurnAngleToward
    and #$F0
    sta OBJ_WORK_D,x
    sec
    sbc <zTemp02
    clc
    adc #$10
    cmp #$20
    bcs @at3
    lda OBJ_WORK_E,x
    cmp #$04
    bcc @at4
    lda OBJ_WORK_F,x
    cmp #$10
    bcc @at4
    lda #$04
    sta OBJ_WORK_E,x
    lda #$10
    sta OBJ_WORK_F,x
    rts
@at4:
    lda OBJ_WORK_F,x
    clc
    adc #$20
    sta OBJ_WORK_F,x
    lda OBJ_WORK_E,x
    adc #$00
    sta OBJ_WORK_E,x
@at6:
    rts
@at3:
    lda OBJ_WORK_E,x
    bne @at5
    lda OBJ_WORK_F,x
    cmp #$50
    bcc @at6
@at5:
    lda OBJ_WORK_F,x
    sec
    sbc #$20
    sta OBJ_WORK_F,x
    lda OBJ_WORK_E,x
    sbc #$00
    sta OBJ_WORK_E,x
    rts

; @original FlipPlayerBySide0A9C 70:B990
; WHAT IT DOES: In any state but 0, sets the player's sprite flip by the side the player is on, as OBJ_START_ARG
; turns it (Stage 06's overlay).
; HOW: SideOfPlayer EOR OBJ_START_ARG, bit 0 indexes a table.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
FlipPlayerBySide0A9C:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    JUMP VecLoadObjectRecord
@at0:
    CALL VecSideOfPlayer
    eor OBJ_START_ARG,x
    and #$01
    tay
    lda FlipPlayerBySide0A9CFlips,y
    sta OBJ_SPRITE_FLIP
    rts

; @original LoadAndLockScroll0A9C 70:B9BE
; WHAT IT DOES: State 0 loads the record and sets the scroll's X limit high byte to one screen past its low limit;
; other states go on at $B9CE (Stage 06's overlay).
; HOW: A test of the state; LoadObjectRecord; INC and a store.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
LoadAndLockScroll0A9C:
.a8
.i8
    lda OBJ_STATE,x
    bne WaitForFifthHit0A9C
    CALL VecLoadObjectRecord
    lda ScrollXMinHi
    inc a
    sta ScrollXMaxHi

; @original JustReturn0A9C 70:B9CD
; WHAT IT DOES: Returns at once (Stage 06's overlay).
; HOW: RTS.
; Entry: nothing in the registers. Exit: A, X, Y and the flags as its last instruction or call left them.
JustReturn0A9C:
.a8
.i8
    rts

; @original WaitForFifthHit0A9C 70:B9CE
; WHAT IT DOES: In state 1, once the object has been hit 5 times or more and a slot from $30 is free, keeps the hit
; count in OBJ_WORK_E and steps the state on; other states go on at $BA1D (Stage 06's overlay).
; HOW: DEC of the state, a compare of OBJ_HIT_TAKEN, FindFreeSlotFrom30.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object; A its state. Exit: A, X, Y and the flags as its last instruction or call left them.
WaitForFifthHit0A9C:
.a8
.i8
    dec a
    bne PlayListSoundThenSpawn0A9C
    lda OBJ_HIT_TAKEN,x
    cmp #$05
    bcc JustReturn0A9C
    sta OBJ_WORK_E,x
    CALL VecFindFreeSlotFrom30
    bcc JustReturn0A9C
    lda OBJ_WORK_D,x
    beq StepStateOn0A9C
    lda OBJ_HIT_TAKEN,x
    bra StepStateOn0A9C

; @original StartKindInYGuarded0A9C 70:B9EC
; WHAT IT DOES: Starts an object of kind A in slot Y at the object's place, with OBJ_INVULN_TIMER $10 and
; OBJ_START_ARG 2, and steps the object's state on (Stage 06's overlay).
; HOW: StartObjectAtPlace, two stores, a fall into $B9F9.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object; Y the free slot; A the kind. Exit: A, X, Y and the flags as its last instruction or call
; left them.
StartKindInYGuarded0A9C:
.a8
.i8
    CALL VecStartObjectAtPlace
    lda #$10
    sta OBJ_INVULN_TIMER,y
    lda #$02
    sta OBJ_START_ARG,y

; @original StepStateOn0A9C 70:B9F9
; WHAT IT DOES: Steps the object's state on (Stage 06's overlay).
; HOW: INC.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
StepStateOn0A9C:
.a8
.i8
    inc OBJ_STATE,x
    rts

; @original SpawnNextKind0A9C 70:B9FD
; WHAT IT DOES: With a free slot from $30, puts the object back to state 0 and starts kind $8B there when
; OBJ_WORK_E is $FF, or a kind chosen at random otherwise (Stage 06's overlay).
; HOW: FindFreeSlotFrom30, a compare, then $B9EC or $BA3F.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
SpawnNextKind0A9C:
.a8
.i8
    CALL VecFindFreeSlotFrom30
    bcc JustReturn0A9C
    stz OBJ_STATE,x
    lda OBJ_WORK_E,x
    cmp #$FF
    bne StartRandomKind0A9C
    lda #$8B
    bra StartKindInYGuarded0A9C

; @original PlayListSoundThenSpawn0A9C 70:BA1D
; WHAT IT DOES: Plays the frame list at $BA5C, playing sound $A7 as steps 2 and 6 begin; when the list ends, spawns
; the next object (Stage 06's overlay).
; HOW: StepObjectFrames, compares of the animation timer and step, SoundCommand; $B9FD at the end.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object; Y as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
PlayListSoundThenSpawn0A9C:
.a8
.i8
    rep #$20
    .a16
    lda #.loword((StartRandomKind0A9CKinds+$8))
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    beq SpawnNextKind0A9C
    lda OBJ_ANIM_TIMER,x
    bne JustReturn0A9C
    lda OBJ_ANIM_STEP,x
    cmp #$02
    beq @at0
    cmp #$06
    bne JustReturn0A9C
@at0:
    lda #$A7
    JUMP VecSoundCommand

; @original StartRandomKind0A9C 70:BA3F
; WHAT IT DOES: Starts one of eight kinds, chosen at random, in slot Y (Stage 06's overlay).
; HOW: NextRandom's low three bits index a table; then $B9EC.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object; Y the free slot. Exit: A, X, Y and the flags as its last instruction or call left them.
StartRandomKind0A9C:
.a8
.i8
    CALL VecNextRandom
    and #$07
    phy
    tay
    lda StartRandomKind0A9CKinds,y
    ply
    bra StartKindInYGuarded0A9C

; @original BreakIntoArgKind0A9C 70:BA6F
; WHAT IT DOES: State 0 loads the record with hit box Y offset $D0; state 1 plays the list at $BAB4 and, once hit 5
; times or more with a slot from $30 free, starts the kind in OBJ_START_ARG there (OBJ_INVULN_TIMER $10), shows
; frame $0D, steps the state on, starts a debris burst and plays sound $19 (Stage 06's overlay).
; HOW: A test of the state; StepObjectFrames; a compare; FindFreeSlotFrom30, StartObjectAtPlace, StartDebrisBurst.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
BreakIntoArgKind0A9C:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    lda #$D0
    sta OBJ_HITBOX_DY,x
@at1:
    rts
@at0:
    dec a
    bne @at1
    rep #$20
    .a16
    lda #.loword(ListBAB4_s6)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    lda OBJ_HIT_TAKEN,x
    cmp #$05
    bcc @at1
    CALL VecFindFreeSlotFrom30
    bcc @at1
    lda OBJ_START_ARG,x
    CALL VecStartObjectAtPlace
    lda #$10
    sta OBJ_INVULN_TIMER,y
    lda #$0D
    sta OBJ_FRAME,x
    inc OBJ_STATE,x
    lda #$01
    CALL StartDebrisBurst
    lda #$19
    JUMP VecSoundCommand

; @original TurnOnFifthHit0A9C 70:BABF
; WHAT IT DOES: State 0 loads the record. State 1: with OBJ_START_ARG set and it and both neighbours facing left,
; starts a kind $88 (slot from $30, OBJ_INVULN_TIMER $10) and puts all three in state 3; else on its fifth hit
; turns round, waits $20 frames in state 2 with sound $3A, then goes back to state 1 (Stage 06's overlay).
; HOW: Two DECs of the state; an AND of three facings; compares; FindFreeSlotFrom30.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object; Y as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
TurnOnFifthHit0A9C:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    JUMP VecLoadObjectRecord
@at0:
    dec a
    bne @at1
    lda OBJ_START_ARG,x
    beq @at2
    lda OBJ_FACING_LEFT,x
    and OBJ_FACING_LEFT+1,x
    and OBJ_FACING_LEFT-1,x
    bne @at3
@at2:
    lda OBJ_HIT_TAKEN,x
    cmp #$05
    bne @at4
    lda OBJ_FACING_LEFT,x
    eor #$01
    sta OBJ_FACING_LEFT,x
    lda #$20
    sta OBJ_WORK_D,x
    inc OBJ_STATE,x
    lda #$3A
    JUMP VecSoundCommand
@at1:
    dec a
    bne @at4
    dec OBJ_WORK_D,x
    bne @at4
    dec OBJ_STATE,x
@at4:
    rts
@at3:
    CALL VecFindFreeSlotFrom30
    bcc @at2
    lda #$88
    CALL VecStartObjectAtPlace
    lda #$10
    sta OBJ_INVULN_TIMER,y
    lda #$03
    sta OBJ_STATE,x
    sta OBJ_STATE+1,x
    sta OBJ_STATE-1,x
    rts

; @original RandomMinusOneToOne0A9C 70:BC5A
; WHAT IT DOES: Gives a random step of -1, 0 or 1 (Stage 06's overlay).
; HOW: NextRandom's bit 0, plus 1 on odd frames of zWaveCounter, less 1.
; PORT: routines of other files by CALL and JUMP.
; Entry: nothing in the registers. Exit: A $FF, 0 or 1; N, Z and C from the SBC.
RandomMinusOneToOne0A9C:
.a8
.i8
    CALL VecNextRandom
    and #$01
    BBR_KEEP 0, <zWaveCounter, @at0
    inc a
@at0:
    sec
    sbc #$01
    rts

; @original SoundOnce0A9C 70:BC67
; WHAT IT DOES: The first time only (OBJ_WORK_F 0), sets OBJ_WORK_F and plays sound $AB, through
; MarkAndSoundAB0A9C; else returns through the RTS after it (Stage 06's overlay).
; HOW: A test; the rest is MarkAndSoundAB0A9C's or ReturnAfterSound0A9C's.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
SoundOnce0A9C:
.a8
.i8
    lda OBJ_WORK_F,x
    bne ReturnAfterSound0A9C
    JUMP MarkAndSoundAB0A9C

; @original ReturnAfterSound0A9C 70:BC74
; WHAT IT DOES: Returns: the RTS that ends MarkAndSoundAB0A9C, which SoundOnce0A9C branches to when the sound has
; been made (Stage 06's overlay).
; HOW: RTS.
; Entry: nothing. Exit: A, X, Y and the flags as its last instruction or call left them.
ReturnAfterSound0A9C:
.a8
.i8
    rts

; @original RandomMinusTwoToTwo0A9C 70:BD22
; WHAT IT DOES: Gives a random step of -2 to 2 (Stage 06's overlay).
; HOW: NextRandom's low two bits, plus 1 on odd frames of zWaveCounter, less 2.
; PORT: routines of other files by CALL and JUMP.
; Entry: nothing in the registers. Exit: A $FE to 2; N, Z and C from the SBC.
RandomMinusTwoToTwo0A9C:
.a8
.i8
    CALL VecNextRandom
    and #$03
    BBR_KEEP 0, <zWaveCounter, @at0
    inc a
@at0:
    sec
    sbc #$02
    rts

; @original EnterFromScreenEdge0A9D 71:C62E
; WHAT IT DOES: State 0 loads the record and puts the object $0C below the player at a screen edge: at X -$10
; moving right at $0120 (facing left set) when the player is at X $C0 or more, or from $40 up facing left; else at
; X $0110 moving left at $0120, one time in eight with OBJ_WORK_C $21, OBJ_WORK_F 1 and sprite attribute $8D. Later
; states go on at $C69F (Stage 06's overlay).
; HOW: Compares of the player's X and facing; stores; PlayerDistanceSum's low three bits. OBJ_Y (the player's plus $0C), OBJ_X and OBJ_VX are 16-bit adds/stores.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
EnterFromScreenEdge0A9D:
.a8
.i8
    lda OBJ_STATE,x
    beq @at0
    jmp BobAlongCosine0A9D
@at0:
    CALL VecLoadObjectRecord
    txa
    asl a
    tay
    rep #$20
    .a16
    clc
    lda OBJ_Y
    adc #$000C
    sta OBJ_Y,y
    sep #$20
    .a8
    lda OBJ_X
    cmp #$40
    bcc @at1
    cmp #$C0
    bcs @at2
    lda OBJ_FACING_LEFT
    beq @at1
@at2:
    lda #$01
    sta OBJ_FACING_LEFT,x
    rep #$20
    .a16
    lda #$FFF0
    sta OBJ_X,y
    lda #$0120
    sta OBJ_VX,y
    sep #$20
    .a8
    rts
@at1:
    rep #$20
    .a16
    lda #$0110
    sta OBJ_X,y
    lda #$FEE0
    sta OBJ_VX,y
    sep #$20
    .a8
    CALL VecPlayerDistanceSum
    and #$07
    bne @at3
    lda #$21
    sta OBJ_WORK_C,x
    lda #$01
    sta OBJ_WORK_F,x
    lda #$8D
    sta OBJ_SPRITE_ATTR,x
@at3:
    rts

; @original BobAlongCosine0A9D 71:C69F
; WHAT IT DOES: Plays the list at $C6EF (two frames on while rising), moves across by its X speed, and takes its Y
; speed from the cosine of OBJ_WORK_D at an amplitude of $0240, stepping OBJ_WORK_D:E on by $0280 a frame (Stage
; 06's overlay).
; HOW: StepObjectFrames, ApplyVelocityX, ScaleByCosine, ApplyVelocityY, a 16-bit add. OBJ_VY's sign is tested as the word; the speed word $0240 and the product (SpriteFlipMask-zPlaneRowsLeft) into OBJ_VY are 16-bit; OBJ_WORK_D-E are separate byte arrays, added as bytes.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
BobAlongCosine0A9D:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(ListC6EF_s6)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bcc @at0
    txa
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_VY,y
    sep #$20
    .a8
    bpl @at0
    lda OBJ_FRAME,x
    clc
    adc #$02
    sta OBJ_FRAME,x
@at0:
    CALL VecApplyVelocityX
    rep #$20
    .a16
    lda #$0240
    sta <zTemp00
    sep #$20
    .a8
    lda OBJ_WORK_D,x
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
    lda OBJ_WORK_F,x
    asl a
    tay
    lda OBJ_WORK_E,x
    clc
    adc #$80
    sta OBJ_WORK_E,x
    lda OBJ_WORK_D,x
    adc #$02
    sta OBJ_WORK_D,x
    rts

; @original FlipThenRunState0A9D 71:C716
; WHAT IT DOES: Sets the sprite flip by place, then runs the routine of the object's state (Stage 06's overlay).
; HOW: FlipBelowRow50AtRight0A9D; a jump table by the state.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
FlipThenRunState0A9D:
.a8
.i8
    CALL FlipBelowRow50AtRight0A9D
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda FlipThenRunState0A9DStates,y
    sta <zTemp00
    sep #$20
    .a8
    xba
    jmp (zTemp00)

; @original LoadThenStateByArg0A9D 71:C76D
; WHAT IT DOES: Loads the record; with OBJ_START_ARG 1 faces left and goes to state 2 with speeds $0140 across and
; $00A0 down; with any other nonzero OBJ_START_ARG goes to state 5 (Stage 06's overlay).
; HOW: Two compares, stores. OBJ_VX = $0140 and OBJ_VY = $00A0 are 16-bit stores.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
LoadThenStateByArg0A9D:
.a8
.i8
    CALL VecLoadObjectRecord
    lda OBJ_START_ARG,x
    beq @at0
    cmp #$01
    beq @at1
    lda #$05
    sta OBJ_STATE,x
@at0:
    rts
@at1:
    lda #$01
    sta OBJ_FACING_LEFT,x
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$0140
    sta OBJ_VX,y
    lda #$00A0
    sta OBJ_VY,y
    sep #$20
    .a8
    lda #$02
    sta OBJ_STATE,x
    rts

; @original PlayFaceUntilNear0A9D 71:C79E
; WHAT IT DOES: Plays the list at $C7BE, faces the player, and goes to state 3 when the player is less than $60
; away across (Stage 06's overlay).
; HOW: StepObjectFrames, SideOfPlayer, DistanceXToPlayer and a compare.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
PlayFaceUntilNear0A9D:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(ListC7BE_s6)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
    CALL VecDistanceXToPlayer
    cmp #$60
    bcs @at0
    lda #$03
    sta OBJ_STATE,x
@at0:
    rts

; @original MoveUntilFarAndPast0A9D 71:C7C3
; WHAT IT DOES: Moves; when the player is $4C or more away across and the object's stage X has high byte $0A or
; more and low byte $7C or more, steps the state on (Stage 06's overlay).
; HOW: ApplyVelocity, DistanceXToPlayer, the scroll added to X, two compares. The level X (ScrollX low and ScrollXHiScreen as the high half built with xba, plus OBJ_X as a word) is one 16-bit add; its high half is compared, its low half stored in zTemp00.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
MoveUntilFarAndPast0A9D:
.a8
.i8
    CALL VecApplyVelocity
    CALL VecDistanceXToPlayer
    cmp #$4C
    bcc @at0
    txa
    asl a
    tay
    lda ScrollXHiScreen
    xba
    lda ScrollX
    rep #$20
    .a16
    clc
    adc OBJ_X,y
    sep #$20
    .a8
    sta <zTemp00
    xba
    cmp #$0A
    bcc @at1
    lda <zTemp00
    cmp #$7C
    bcc @at1
@at0:
    inc OBJ_STATE,x
@at1:
    rts

; @original ChooseByPlayerDistance0A9D 71:C7FE
; WHAT IT DOES: Hit 1 to 4 times, sets OBJ_WORK_D 2; otherwise runs the choice made for the player's distance
; across, in bands of 16 pixels (Stage 06's overlay).
; HOW: The distance's top four bits index a choice; twice the choice indexes a jump table.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
ChooseByPlayerDistance0A9D:
.a8
.i8
    lda OBJ_HIT_TAKEN,x
    beq @at0
    cmp #$05
    bcs @at0
    jmp SetWorkD2_0A9E
@at0:
    CALL VecDistanceXToPlayer
    lsr a
    lsr a
    lsr a
    lsr a
    tay
    lda ChooseByPlayerDistance0A9DChoices,y
    asl a
    tay
    rep #$20
    .a16
    lda ChooseByPlayerDistance0A9DRoutines,y
    sta <zTemp00
    sep #$20
    .a8
    xba
    jmp (zTemp00)

; @original PickWorkDByChance0A9E 71:C83A
; WHAT IT DOES: Sets OBJ_WORK_D at random: 3 for two chances in eight, 2 for one, 1 for one, 0 for the other four
; (Stage 06's overlay).
; HOW: PlayerDistanceSum's low three bits and compares.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
PickWorkDByChance0A9E:
.a8
.i8
    CALL VecPlayerDistanceSum
    and #$07
    cmp #$02
    bcc SetWorkD3_0A9E
    cmp #$02
    beq SetWorkD2_0A9E
    cmp #$03
    beq SetWorkD1_0A9E

; @original ClearWorkD0A9E 71:C84B
; WHAT IT DOES: Sets OBJ_WORK_D to 0 (Stage 06's overlay).
; HOW: One store.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
ClearWorkD0A9E:
.a8
.i8
    stz OBJ_WORK_D,x
    rts

; @original PickWorkDByChanceAndFacing0A9E 71:C84F
; WHAT IT DOES: Sets OBJ_WORK_D at random: 3, 2 or 0 for one chance in eight each; otherwise 1 when the object
; faces the way the player faces, 0 when not (Stage 06's overlay).
; HOW: PlayerDistanceSum's low three bits, compares, an EOR of the facings.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object; A as the caller set it; C as the caller left it. Exit: A, X, Y and the flags as its last
; instruction or call left them.
PickWorkDByChanceAndFacing0A9E:
.a8
.i8
    CALL VecPlayerDistanceSum
    and #$07
    beq SetWorkD3_0A9E
    cmp #$01
    beq SetWorkD2_0A9E
    cmp #$02
    beq ClearWorkD0A9E
    lda OBJ_FACING_LEFT,x
    eor OBJ_FACING_LEFT
    bne ClearWorkD0A9E

; @original SetWorkD1_0A9E 71:C866
; WHAT IT DOES: Sets OBJ_WORK_D to 1 (Stage 06's overlay).
; HOW: One store.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
SetWorkD1_0A9E:
.a8
.i8
    lda #$01
    sta OBJ_WORK_D,x
    rts

; @original SetWorkD2_0A9E 71:C86C
; WHAT IT DOES: Sets OBJ_WORK_D to 2 (Stage 06's overlay).
; HOW: One store.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
SetWorkD2_0A9E:
.a8
.i8
    lda #$02
    sta OBJ_WORK_D,x
    rts

; @original SetWorkD3_0A9E 71:C872
; WHAT IT DOES: Sets OBJ_WORK_D to 3 (Stage 06's overlay).
; HOW: One store.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
SetWorkD3_0A9E:
.a8
.i8
    lda #$03
    sta OBJ_WORK_D,x
    rts

; @original FallFrameThenLand0A9E 71:C8D5
; WHAT IT DOES: Shows the rising or falling frame by the sign of its Y speed, falls with height 6, and on landing
; goes to state 3, substate 0 (Stage 06's overlay).
; HOW: Bit 7 of the Y speed indexes a table; StopOnLanding. OBJ_VY's high byte alone is rotated for its sign (byte data).
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object; C as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
FallFrameThenLand0A9E:
.a8
.i8
    txa
    asl a
    tay
    lda OBJ_VY+1,y
    rol a
    rol a
    and #$01
    tay
    lda FallFrameThenLand0A9EFrames,y
    sta OBJ_FRAME,x
    lda #$06
    CALL VecStopOnLanding
    bcc @at0
    lda #$03
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at0:
    rts

; @original HitCheckThenRunState0A9E 71:C8F5
; WHAT IT DOES: Goes to state 6 when hit, then runs the routine of the object's state (Stage 06's overlay).
; HOW: The call at $C918; a jump table by the state.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
HitCheckThenRunState0A9E:
.a8
.i8
    jsr State6WhenHitBit7_0A9E
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda HitCheckThenRunState0A9EStates,y
    sta <zTemp00
    sep #$20
    .a8
    xba
    jmp (zTemp00)

; @original State6WhenHitBit7_0A9E 71:C918
; WHAT IT DOES: Puts the object in state 6 when bit 7 of OBJ_HIT_STATUS is set (Stage 06's overlay).
; HOW: An AND and a store.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
State6WhenHitBit7_0A9E:
.a8
.i8
    lda OBJ_HIT_STATUS,x
    and #$80
    beq @at0
    lda #$06
    sta OBJ_STATE,x
@at0:
    rts

; @original LandThenStateOn0A9E 71:C934
; WHAT IT DOES: Falls with height 8 and on landing steps the state on (Stage 06's overlay).
; HOW: StopOnLanding, INC.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object; Y as the caller set it; C as the caller left it. Exit: A, X, Y and the flags as its last
; instruction or call left them.
LandThenStateOn0A9E:
.a8
.i8
    lda #$08
    CALL VecStopOnLanding
    bcc @at0
    inc OBJ_STATE,x
@at0:
    rts

; @original FacePlayerPlayList0A9E 71:C96E
; WHAT IT DOES: Faces the player and plays the frame list that Y chooses (Stage 06's overlay).
; HOW: SideOfPlayer; Y indexes a word table of lists; StepObjectFrames.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object; Y twice the list's number. Exit: A, X, Y and the flags as its last instruction or call left
; them.
FacePlayerPlayList0A9E:
.a8
.i8
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
    rep #$20
    .a16
    lda FacePlayerPlayList0A9ELists,y
    sta <zTemp10
    sep #$20
    .a8
    JUMP VecStepObjectFrames

; @original LandThenSubstateOn0A9E 71:CAF9
; WHAT IT DOES: Falls with height 8 and on landing steps the substate on (Stage 06's overlay).
; HOW: StopOnLanding, INC.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object; Y as the caller set it; C as the caller left it. Exit: A, X, Y and the flags as its last
; instruction or call left them.
LandThenSubstateOn0A9E:
.a8
.i8
    lda #$08
    CALL VecStopOnLanding
    bcc @at0
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original BurstIntoSixKind2E0A9E 71:CB1A
; WHAT IT DOES: Starts up to six kind $2E objects (slots from $30) at the object's place with its facing, each with
; OBJ_WORK_D, OBJ_WORK_E and X and Y speeds from its record, then removes the object (Stage 06's overlay).
; HOW: A loop of six with eight times the count indexing the records; ClearObject. Each piece's OBJ_VX and OBJ_VY are 16-bit stores of the table's big-endian bytes (swapped with xba).
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
BurstIntoSixKind2E0A9E:
.a8
.i8
    CLY_KEEP
@at1:
    sty <zBurstCount
    CALL VecFindFreeSlotFrom30
    bcc @at0
    lda #$2E
    CALL VecStartObjectAtPlace
    lda OBJ_FACING_LEFT,x
    sta OBJ_FACING_LEFT,y
    stx <zClimbStepBefore
    lda <zBurstCount
    asl a
    asl a
    asl a
    tax
    lda BurstIntoSixKind2E0A9EParts,x
    sta OBJ_WORK_D,y
    lda BurstIntoSixKind2E0A9EParts+1,x
    sta OBJ_WORK_E,y
    tya
    asl a
    tay
    rep #$20
    .a16
    lda BurstIntoSixKind2E0A9EParts+2,x
    xba
    sta OBJ_VX,y
    lda BurstIntoSixKind2E0A9EParts+4,x
    xba
    sta OBJ_VY,y
    sep #$20
    .a8
    ldx <zClimbStepBefore
    ldy <zBurstCount
    iny
    cpy #$06
    bcc @at1
@at0:
    JUMP VecClearObject

; @original LeapTowardPlayer0A9E 71:CB95
; WHAT IT DOES: State 0 loads the record, lifts the object 16 pixels, and gives it a speed of $FB80 up and an X
; speed toward the player that grows with the distance; later states go on at $CBE0 (Stage 06's overlay).
; HOW: ApplyVelocityY; the distance over 32 indexes a word table; NegateVelocityX by SideOfPlayer. OBJ_VY's high byte alone is set first (byte data); then OBJ_VX is a 16-bit copy and OBJ_VY = $FB80 a 16-bit store.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
LeapTowardPlayer0A9E:
.a8
.i8
    lda OBJ_STATE,x
    bne FlyListWithGravity0A9E
    CALL VecLoadObjectRecord
    txa
    asl a
    tay
    lda #$F0
    sta OBJ_VY+1,y
    CALL VecApplyVelocityY
    CALL VecDistanceXToPlayer
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda LeapTowardPlayer0A9ESpeeds,y
    sta OBJ_VX,x
    lda #$FB80
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    CALL VecSideOfPlayer
    and #$01
    beq @at0
    CALL VecNegateVelocityX
@at0:
    rts

; @original FlyListWithGravity0A9E 71:CBE0
; WHAT IT DOES: Plays the list at $C9B9, adds $24 to the Y speed and moves (Stage 06's overlay).
; HOW: StepObjectFrames, a 16-bit add, ApplyVelocity. OBJ_VY gets $24 added as one 16-bit add.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
FlyListWithGravity0A9E:
.a8
.i8
    rep #$20
    .a16
    lda #.loword((ListC98B_s6+$2E))
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    txa
    asl a
    tay
    rep #$20
    .a16
    clc
    lda OBJ_VY,y
    adc #$0024
    sta OBJ_VY,y
    sep #$20
    .a8
    JUMP VecApplyVelocity

; @original FlyThenBecomeKind9B0A9E 71:CBFF
; WHAT IT DOES: State 0 loads the record and turns its X speed toward the player; later, while OBJ_WORK_E counts
; down, plays the list OBJ_WORK_D chooses and moves with gravity; on zero becomes kind $9B in state 0 (Stage 06's
; overlay).
; HOW: DEC; twice OBJ_WORK_D indexes a word table; ApplyGravityUnlimited, ApplyVelocity.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
FlyThenBecomeKind9B0A9E:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    CALL VecSideOfPlayer
    and #$01
    beq @at1
    CALL VecNegateVelocityX
@at1:
    rts
@at0:
    dec OBJ_WORK_E,x
    bne @at2
    lda #$9B
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    rts
@at2:
    lda OBJ_WORK_D,x
    asl a
    tay
    rep #$20
    .a16
    lda FlyThenBecomeKind9B0A9ELists,y
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    CALL VecApplyGravityUnlimited
    JUMP VecApplyVelocity

; @original RunStateUnlessSlowed0A9E 71:CC40
; WHAT IT DOES: Lets the player touch the object and starts its hit state; unless time is slowed this frame, hops,
; sets its hit box and runs the routine of its state (Stage 06's overlay).
; HOW: The calls at $CC6E, $CC79 and $CC93; HopAndSettle, SetHitboxByFrame; a jump table by the state.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
RunStateUnlessSlowed0A9E:
.a8
.i8
    jsr ContactBox14By20_0A9E
    jsr State4WhenHitBit7_0A9E
    jsr SkipFrameWhenSlowed0A9E
    bcc @at0
    rts
@at0:
    CALL HopAndSettle
    CALL SetHitboxByFrame
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda RunStateUnlessSlowed0A9EStates,y
    sta <zTemp00
    sep #$20
    .a8
    xba
    jmp (zTemp00)

; @original ContactBox14By20_0A9E 71:CC6E
; WHAT IT DOES: Tests the object's touch with the player with a $14 by $20 box (Stage 06's overlay).
; HOW: Two stores, then ContactWithPlayer.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
ContactBox14By20_0A9E:
.a8
.i8
    lda #$14
    sta <zTemp08
    lda #$20
    sta <zTemp09
    JUMP ContactWithPlayer

; @original State4WhenHitBit7_0A9E 71:CC79
; WHAT IT DOES: Outside state 4, when bit 7 of OBJ_HIT_STATUS is set, restarts the animation in state 4 (Stage 06's
; overlay).
; HOW: A compare, an AND, stores.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
State4WhenHitBit7_0A9E:
.a8
.i8
    lda OBJ_STATE,x
    cmp #$04
    beq @at0
    lda OBJ_HIT_STATUS,x
    and #$80
    beq @at0
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$04
    sta OBJ_STATE,x
@at0:
    rts

; @original SkipFrameWhenSlowed0A9E 71:CC93
; WHAT IT DOES: In states other than 0 and 4, while time is slowed (TimeSlowMode not 0), says whether to skip this
; frame by the pattern of the mode (mode 2 has its own) (Stage 06's overlay).
; HOW: zWaveCounter's low three bits plus $18 index a pattern table.
; Entry: X the object; D as the caller left it. Exit: C set to skip the frame; C clear to run it.
SkipFrameWhenSlowed0A9E:
.a8
.i8
    lda OBJ_STATE,x
    beq @at0
    cmp #$04
    beq @at0
    lda TimeSlowMode
    beq @at0
    cmp #$02
    bne @at1
    lda <zWaveCounter
    and #$07
    clc
    adc #$18
    tay
    lda SkipFrameWhenSlowed0A9EPattern2,y
    beq @at0
@at2:
    sec
    rts
@at1:
    lda <zWaveCounter
    and #$07
    clc
    adc #$18
    tay
    lda SkipFrameWhenSlowed0A9EPattern,y
    bne @at2
@at0:
    clc
    rts

; @original PlayAlternateListThenState1_0A9E 71:CE4F
; WHAT IT DOES: Plays one of two lists by bit 0 of OBJ_WORK_H; when it ends, steps OBJ_WORK_H on and goes to state
; 1 (Stage 06's overlay).
; HOW: Bit 0 of OBJ_WORK_H indexes a word table; StepObjectFrames.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
PlayAlternateListThenState1_0A9E:
.a8
.i8
    lda OBJ_WORK_H,x
    and #$01
    asl a
    tay
    rep #$20
    .a16
    lda PlayAlternateListThenState1_0A9ELists,y
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    inc OBJ_WORK_H,x
    lda #$01
    sta OBJ_STATE,x
@at0:
    rts

; @original PickMoveAtRandom0A9E 71:CE9E
; WHAT IT DOES: Goes back to state 1 when the player is on the side away from its facing (as OBJ_WORK_H's bit 0
; turns it); else picks OBJ_WORK_I and then OBJ_WORK_K at random, takes OBJ_WORK_J by bit 0 of OBJ_WORK_H and steps
; the substate on (Stage 06's overlay).
; HOW: SideOfPlayer and a compare; NextRandom's low four and two bits index tables.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
PickMoveAtRandom0A9E:
.a8
.i8
    lda OBJ_FACING_LEFT,x
    eor OBJ_WORK_H,x
    and #$01
    sta <zTemp08
    CALL VecSideOfPlayer
    and #$01
    cmp <zTemp08
    beq @at0
    lda #$01
    sta OBJ_STATE,x
    rts
@at0:
    CALL VecNextRandom
    and #$0F
    tay
    lda PickMoveAtRandom0A9EMoves,y
    sta OBJ_WORK_I,x
    asl a
    asl a
    sta <zTemp00
    CALL VecNextRandom
    and #$03
    clc
    adc <zTemp00
    tay
    lda PickMoveAtRandom0A9EWorkK,y
    sta OBJ_WORK_K,x
    lda OBJ_WORK_H,x
    and #$01
    tay
    lda PickMoveAtRandom0A9EWorkJ,y
    sta OBJ_WORK_J,x
    inc OBJ_SUBSTATE,x
    rts

; @original ThrowKindByWorkI0A9E 71:CF04
; WHAT IT DOES: With a slot from $30, starts the kind OBJ_WORK_I chooses there with OBJ_WORK_D its OBJ_WORK_I, the
; object's facing and slot (OBJ_WORK_F), and an X speed of $F8, or $EE and the facing reversed when OBJ_WORK_J is
; set; steps the substate on. With none, stands in state 1 (Stage 06's overlay).
; HOW: FindFreeSlotFrom30, a table read, StartObjectAtPlace, stores; else $CF96. The new object's OBJ_VX high byte alone is stored (byte data).
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object; Y as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
ThrowKindByWorkI0A9E:
.a8
.i8
    CALL VecFindFreeSlotFrom30
    bcs @at0
    jmp StandInState1_0A9E
@at0:
    sty <zBurstCount
    ldy OBJ_WORK_I,x
    lda ThrowKindByWorkI0A9EKinds,y
    ldy <zBurstCount
    CALL VecStartObjectAtPlace
    lda OBJ_WORK_I,x
    sta OBJ_WORK_D,y
    lda OBJ_FACING_LEFT,x
    sta OBJ_FACING_LEFT,y
    txa
    sta OBJ_WORK_F,y
    lda OBJ_WORK_J,x
    bne @at1
    phx
    tya
    asl a
    tax
    lda #$F8
    sta OBJ_VX+1,x
    plx
    bra @at2
@at1:
    phx
    tya
    asl a
    tax
    lda #$EE
    sta OBJ_VX+1,x
    plx
    lda OBJ_FACING_LEFT,y
    eor #$01
    sta OBJ_FACING_LEFT,y
@at2:
    inc OBJ_SUBSTATE,x
    rts

; @original PlayListByWorkIJ0A9E 71:CF49
; WHAT IT DOES: Plays the list OBJ_WORK_I and OBJ_WORK_J choose; when it ends, steps the substate on (Stage 06's
; overlay).
; HOW: Twice OBJ_WORK_I plus OBJ_WORK_J indexes a word table; StepObjectFrames.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
PlayListByWorkIJ0A9E:
.a8
.i8
    lda OBJ_WORK_I,x
    asl a
    clc
    adc OBJ_WORK_J,x
    tay
    rep #$20
    .a16
    lda PlayListByWorkIJ0A9ELists,y
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original StandInState1_0A9E 71:CF96
; WHAT IT DOES: Puts the object in state 1 with frame $80, or $83 when OBJ_WORK_J is set (Stage 06's overlay).
; HOW: Stores.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
StandInState1_0A9E:
.a8
.i8
    lda #$01
    sta OBJ_STATE,x
    lda #$80
    sta OBJ_FRAME,x
    lda OBJ_WORK_J,x
    beq @at0
    lda #$83
    sta OBJ_FRAME,x
@at0:
    rts

; @original RenumberKind30ThenClear0A9E 71:CFAB
; WHAT IT DOES: Plays one of two lists by bit 0 of OBJ_WORK_H; when it ends, numbers the kind $30 objects below
; state 4 in slots OBJ_WORK_M to OBJ_WORK_N from 0 (OBJ_START_ARG) and gives each the first one's slot
; (OBJ_WORK_M), then removes the object (Stage 06's overlay).
; HOW: A word table by bit 0; a loop over the slots; ClearObject.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
RenumberKind30ThenClear0A9E:
.a8
.i8
    lda OBJ_WORK_H,x
    and #$01
    asl a
    tay
    rep #$20
    .a16
    lda RenumberKind30ThenClear0A9ELists,y
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    ldy OBJ_WORK_M,x
    stz <zTemp00
    lda OBJ_WORK_N,x
    sta <zTemp01
    inc <zTemp01
@at3:
    lda OBJ_KIND,y
    cmp #$30
    bne @at1
    lda OBJ_STATE,y
    cmp #$04
    bcs @at1
    lda <zTemp00
    bne @at2
    sty <zTemp03
@at2:
    lda <zTemp00
    sta OBJ_START_ARG,y
    lda <zTemp03
    sta OBJ_WORK_M,y
    inc <zTemp00
@at1:
    iny
    cpy <zTemp01
    bcc @at3
    CALL VecClearObject
@at0:
    rts

; @original SetFlightAndSpawnKind33_0A9F 71:D028
; WHAT IT DOES: Loads the record with OBJ_WORK_E $28, moves across (X speed reversed facing left), takes X and Y
; speeds by OBJ_WORK_D and the facing, and starts a kind $33 (slot from $50) with its OBJ_WORK_F (Stage 06's
; overlay).
; HOW: Eight times OBJ_WORK_D plus four times the facing indexes four-byte records; FindFreeSlotFrom50. OBJ_VX and OBJ_VY are 16-bit copies from the table.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
SetFlightAndSpawnKind33_0A9F:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$28
    sta OBJ_WORK_E,x
    lda OBJ_FACING_LEFT,x
    beq @at0
    CALL VecNegateVelocityX
@at0:
    CALL VecApplyVelocityX
    lda OBJ_WORK_D,x
    asl a
    asl a
    asl a
    sta <zTemp00
    lda OBJ_FACING_LEFT,x
    asl a
    asl a
    clc
    adc <zTemp00
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda SetFlightAndSpawnKind33_0A9FSpeeds,y
    sta OBJ_VX,x
    lda SetFlightAndSpawnKind33_0A9FSpeeds+2,y
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    CALL VecFindFreeSlotFrom50
    bcc @at1
    lda #$33
    CALL VecStartObjectAtPlace
    lda OBJ_WORK_F,x
    sta OBJ_WORK_F,y
@at1:
    rts

; @original WaitThenArmFollowY0A9F 71:D085
; WHAT IT DOES: Counts OBJ_WORK_E down; on zero plays sound $25, turns the hit box on, restarts the animation and
; steps the state on; then follows its parent's Y (Stage 06's overlay).
; HOW: DEC, SoundCommand, stores, then $D0A0.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object; Y as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
WaitThenArmFollowY0A9F:
.a8
.i8
    dec OBJ_WORK_E,x
    bne @at0
    lda #$25
    CALL VecSoundCommand
    lda #$02
    sta OBJ_HITBOX_ON,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_STATE,x
@at0:
    jmp FollowParentYOrClear0A9F

; @original FollowParentYOrClear0A9F 71:D0A0
; WHAT IT DOES: Takes the Y position of the slot in OBJ_WORK_F, and removes the object once that slot is in state 4
; (Stage 06's overlay).
; HOW: A copy and a compare; ClearObject. The parent's OBJ_Y low byte alone is copied (byte data).
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
FollowParentYOrClear0A9F:
.a8
.i8
    ldy OBJ_WORK_F,x
    phx
    tya
    asl a
    tax
    lda OBJ_Y,x
    plx
    xba
    phy
    txa
    asl a
    tay
    xba
    sta OBJ_Y,y
    ply
    lda OBJ_STATE,y
    cmp #$04
    bne @at0
    JUMP VecClearObject
@at0:
    rts

; @original PlayListMoveFall0A9F 71:D0B4
; WHAT IT DOES: Plays the list OBJ_WORK_D chooses and moves; with OBJ_WORK_D 1 also adds $18 to the Y speed (Stage
; 06's overlay).
; HOW: Twice OBJ_WORK_D indexes a word table; StepObjectFrames, ApplyVelocity, a 16-bit add. OBJ_VY gets $18 added as one 16-bit add.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
PlayListMoveFall0A9F:
.a8
.i8
    lda OBJ_WORK_D,x
    asl a
    tay
    rep #$20
    .a16
    lda PlayListMoveFall0A9FLists,y
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    CALL VecApplyVelocity
    lda OBJ_WORK_D,x
    cmp #$01
    bne @at0
    txa
    asl a
    tay
    rep #$20
    .a16
    clc
    lda OBJ_VY,y
    adc #$0018
    sta OBJ_VY,y
    sep #$20
    .a8
@at0:
    rts

; @original MoveAndSpawnKind33_0A9F 71:D10E
; WHAT IT DOES: Loads the record with OBJ_WORK_E $40, moves across (X speed reversed facing left), starts a kind
; $33 (slot from $50) with OBJ_WORK_D 1 and its OBJ_WORK_F, then takes the X speed of its facing and moves across
; again (Stage 06's overlay).
; HOW: NegateVelocityX, ApplyVelocityX, FindFreeSlotFrom50, a table read by the facing. OBJ_VX's high byte alone is stored (byte data).
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object; Y as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
MoveAndSpawnKind33_0A9F:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$40
    sta OBJ_WORK_E,x
    lda OBJ_FACING_LEFT,x
    beq @at0
    CALL VecNegateVelocityX
@at0:
    CALL VecApplyVelocityX
    CALL VecFindFreeSlotFrom50
    bcc @at1
    lda #$33
    CALL VecStartObjectAtPlace
    lda #$01
    sta OBJ_WORK_D,y
    lda OBJ_WORK_F,x
    sta OBJ_WORK_F,y
@at1:
    ldy OBJ_FACING_LEFT,x
    lda MoveAndSpawnKind33_0A9FSpeeds,y
    xba
    txa
    asl a
    tay
    xba
    sta OBJ_VX+1,y
    CALL VecApplyVelocityX
    rts

; @original PlayBoxedListThenClear0A9F 71:D15D
; WHAT IT DOES: Plays the list at $D174 with the hit box of each frame, and removes the object when OBJ_WORK_E runs
; out (Stage 06's overlay).
; HOW: StepObjectFrames, HitBoxByFrame0A9F_197, DEC, ClearObject.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
PlayBoxedListThenClear0A9F:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(ListD174_s6)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    CALL HitBoxByFrame0A9F_197
    dec OBJ_WORK_E,x
    bne @at0
    JUMP VecClearObject
@at0:
    rts

; @original TimedListFollowParent0A9F 71:D1D5
; WHAT IT DOES: State 0 loads the record with sprite set OBJ_WORK_D + 3 and OBJ_WORK_E $28; later plays the list
; OBJ_WORK_D chooses, follows its parent's Y, and is removed when OBJ_WORK_E runs out (Stage 06's overlay).
; HOW: Twice OBJ_WORK_D indexes a word table; StepObjectFrames, DEC, ClearObject or $D0A0.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
TimedListFollowParent0A9F:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    lda OBJ_WORK_D,x
    clc
    adc #$03
    sta OBJ_SPRITE_SET,x
    lda #$28
    sta OBJ_WORK_E,x
    rts
@at0:
    lda OBJ_WORK_D,x
    asl a
    tay
    rep #$20
    .a16
    lda TimedListFollowParent0A9FLists,y
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    dec OBJ_WORK_E,x
    bne @at1
    JUMP VecClearObject
@at1:
    jmp FollowParentYOrClear0A9F

; @original CarrySlotInWorkE0A9F 71:D24D
; WHAT IT DOES: Carries the slot in OBJ_WORK_E: puts it at the object's place, moves it by the offset of the
; object's frame (X reversed facing left), holds its speeds and hits at 0, and puts it back to state 2 when it is
; in state 2 or more (Stage 06's overlay).
; HOW: CopyObjectPlace; twice the frame less $9C indexes two-byte records; ApplyVelocity on that slot; stores. The carried slot's speed high bytes alone are stored and negated (byte data); then its OBJ_VX and OBJ_VY are cleared as 16-bit stores; Y kept.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
CarrySlotInWorkE0A9F:
.a8
.i8
    ldy OBJ_WORK_E,x
    bne @lb2329
    jmp @at0
@lb2329:
    CALL VecCopyObjectPlace
    stx <zClimbStepBefore
    lda OBJ_FRAME,x
    sec
    sbc #$9C
    asl a
    tax
    lda CarrySlotInWorkE0A9FOffsets+1,x
    xba
    lda CarrySlotInWorkE0A9FOffsets,x
    phy
    pha
    tya
    asl a
    tax
    pla
    sta OBJ_VX+1,x
    xba
    sta OBJ_VY+1,x
    ply
    ldx <zClimbStepBefore
    lda OBJ_FACING_LEFT,x
    beq @at1
    phy
    tya
    asl a
    tay
    lda OBJ_VX+1,y
    eor #$FF
    inc a
    sta OBJ_VX+1,y
    ply
@at1:
    SXY_KEEP
    CALL VecApplyVelocity
    phy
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
    ply
    stz OBJ_HIT_TAKEN,x
    SXY_KEEP
    lda OBJ_STATE,y
    cmp #$02
    bcc @at0
    lda #$00
    sta OBJ_HIT_TAKEN,y
    lda #$02
    sta OBJ_STATE,y
@at0:
    rts

; @original RandomWorkDOnZeroG0A9F 71:D2C0
; WHAT IT DOES: When OBJ_WORK_G's low seven bits are 0, sets OBJ_WORK_D to a random 0 to 3 (Stage 06's overlay).
; HOW: An AND, PlayerDistanceSum's low two bits.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object; C as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
RandomWorkDOnZeroG0A9F:
.a8
.i8
    lda OBJ_WORK_G,x
    and #$7F
    bne @at0
    CALL VecPlayerDistanceSum
    and #$03
    sta OBJ_WORK_D,x
@at0:
    rts

; @original SpawnDropByField93_0A9F 71:D2FF
; WHAT IT DOES: Starts kind $84, or with zField93 set the kind it chooses (setting PlayerItemFirstUse and clearing
; zField93; kind 0 starts nothing), in a slot from $30, keeps that slot in OBJ_WORK_E and plays sound $A8 (Stage
; 06's overlay).
; HOW: A table read by zField93, FindFreeSlotFrom30, StartObjectAtPlace, SoundCommand.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object; Y as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
SpawnDropByField93_0A9F:
.a8
.i8
    lda <zField93
    bne @at0
    lda #$84
    bra @at1
@at0:
    tay
    lda #$01
    sta PlayerItemFirstUse
    stz <zField93
    lda SpawnDropByField93_0A9FKinds,y
    beq @at2
@at1:
    pha
    CALL VecFindFreeSlotFrom30
    bcc @at2
    pla
    CALL VecStartObjectAtPlace
    tya
    sta OBJ_WORK_E,x
    lda #$A8
    CALL VecSoundCommand
@at2:
    rts

; @original LandThenStateOn0A9F 71:D337
; WHAT IT DOES: Falls with height $0C and on landing steps the state on (Stage 06's overlay).
; HOW: StopOnLanding, INC.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object; Y as the caller set it; C as the caller left it. Exit: A, X, Y and the flags as its last
; instruction or call left them.
LandThenStateOn0A9F:
.a8
.i8
    lda #$0C
    CALL VecStopOnLanding
    bcc @at0
    inc OBJ_STATE,x
@at0:
    rts

; @original PlayFaceThenWalk0A9F 71:D342
; WHAT IT DOES: Plays the list at $D3BC, faces the player, and walks (Stage 06's overlay).
; HOW: StepObjectFrames, SideOfPlayer, then $D358.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
PlayFaceThenWalk0A9F:
.a8
.i8
    rep #$20
    .a16
    lda #.loword((WalkRightCounted0A9FSpeeds+$10))
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
    jmp WalkUntilEdge0A9F

; @original WalkUntilEdge0A9F 71:D358
; WHAT IT DOES: Walks at the speed of OBJ_WORK_D and its facing; goes to state 3, substate 0 when the move stops
; it, when the terrain on the side it moves to has bit 0 clear, one time in 32, or while the player is in substate
; 1 (Stage 06's overlay).
; HOW: Four times OBJ_WORK_D plus twice the facing indexes a word table; MoveAndLand, ProbeTerrain,
; PlayerDistanceSum. OBJ_VX is one 16-bit copy from the table; its high byte alone is rotated for the sign (byte data).
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
WalkUntilEdge0A9F:
.a8
.i8
    lda OBJ_WORK_D,x
    asl a
    asl a
    sta <zTemp00
    lda OBJ_FACING_LEFT,x
    asl a
    clc
    adc <zTemp00
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda WalkUntilEdge0A9FSpeeds,y
    sta OBJ_VX,x
    sep #$20
    .a8
    plx
    lda #$0C
    CALL VecMoveAndLand
    bcs @at0
    lda #$0C
    sta <SpriteFlipMask
    lda #$01
    CALL VecProbeTerrain
    txa
    asl a
    tay
    lda OBJ_VX+1,y
    rol a
    rol a
    and #$01
    eor #$01
    inc a
    tay
    lda TileHit,y
    and #$01
    beq @at0
    CALL VecPlayerDistanceSum
    and #$1F
    beq @at0
    lda OBJ_SUBSTATE
    cmp #$01
    bne @at1
@at0:
    lda #$03
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at1:
    rts

; @original JumpAtRandomThenLand0A9F 71:D3C3
; WHAT IT DOES: Substate 0 takes one of four X and Y speeds at random (X reversed facing left), restarts the
; animation and steps the substate on; later ones land (Stage 06's overlay).
; HOW: Four times PlayerDistanceSum's low two bits indexes four-byte records; else $D40A. OBJ_VX and OBJ_VY are 16-bit copies from the table.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object; C as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
JumpAtRandomThenLand0A9F:
.a8
.i8
    lda OBJ_SUBSTATE,x
    bne PlayListUntilLanded0A9F
    CALL VecPlayerDistanceSum
    and #$03
    asl a
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda JumpAtRandomThenLand0A9FSpeeds,y
    sta OBJ_VX,x
    lda JumpAtRandomThenLand0A9FSpeeds+2,y
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_SUBSTATE,x
    lda OBJ_FACING_LEFT,x
    beq @at0
    CALL VecNegateVelocityX
@at0:
    rts

; @original PlayListUntilLanded0A9F 71:D40A
; WHAT IT DOES: Plays the list at $D42F and falls with height $0C; on landing restarts the animation in state 2,
; substate 0, with OBJ_WORK_H 0 (Stage 06's overlay).
; HOW: StepObjectFrames, StopOnLandingFrontColumn, stores.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object; Y as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
PlayListUntilLanded0A9F:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(ListD42F_s6)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    lda #$0C
    CALL VecStopOnLandingFrontColumn
    bcc @at0
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$02
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    stz OBJ_WORK_H,x
    rts
@at0:
    rts

; @original WalkRightCounted0A9F 71:D436
; WHAT IT DOES: Plays the list at $D493 facing right and walks at the speed of OBJ_WORK_D; steps the state on
; (substate 0, animation restarted) when the move stops it, when the terrain ahead has bit 0 clear, or when
; OBJ_WORK_F counts out (Stage 06's overlay).
; HOW: Four times OBJ_WORK_D indexes a word table; MoveAndLand, ProbeTerrain, DEC. OBJ_VX is one 16-bit copy from the table; its high byte alone is rotated for the sign (byte data).
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
WalkRightCounted0A9F:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(ListD493_s6)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    stz OBJ_FACING_LEFT,x
    lda OBJ_WORK_D,x
    asl a
    asl a
    sta <zTemp00
    lda OBJ_FACING_LEFT,x
    asl a
    clc
    adc <zTemp00
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda WalkRightCounted0A9FSpeeds,y
    sta OBJ_VX,x
    sep #$20
    .a8
    plx
    lda #$0C
    CALL VecMoveAndLand
    bcs @at0
    lda #$0C
    sta <SpriteFlipMask
    lda #$01
    CALL VecProbeTerrain
    txa
    asl a
    tay
    lda OBJ_VX+1,y
    rol a
    rol a
    and #$01
    eor #$01
    inc a
    tay
    lda TileHit,y
    and #$01
    beq @at0
    dec OBJ_WORK_F,x
    bne @at1
@at0:
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at1:
    rts

; @original PlayListThenRise0A9F_4B2 71:D4B2
; WHAT IT DOES: Plays the list at $D51F; when it ends, stops across, takes a Y speed of $FA00, restarts the
; animation and steps the substate on (Stage 06's overlay).
; HOW: StepObjectFrames, stores. OBJ_VX = 0 and OBJ_VY = $FA00 are 16-bit stores.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
PlayListThenRise0A9F_4B2:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(ListD51F_s6)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$0000
    sta OBJ_VX,y
    lda #$FA00
    sta OBJ_VY,y
    sep #$20
    .a8
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original FlyListThenSpawnKind35_0A9F 71:D4D7
; WHAT IT DOES: Moves with gravity and plays the list at $D528; when it ends, starts a kind $35 (slot from $30),
; takes a Y speed of $FE00, restarts the animation and steps the substate on (Stage 06's overlay).
; HOW: ApplyGravity, ApplyVelocity, StepObjectFrames, FindFreeSlotFrom30, StartObjectAtPlace. OBJ_VY = $FE00 is one 16-bit store.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object; Y as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
FlyListThenSpawnKind35_0A9F:
.a8
.i8
    CALL VecApplyGravity
    CALL VecApplyVelocity
    rep #$20
    .a16
    lda #.loword((ListD51F_s6+$9))
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    CALL VecFindFreeSlotFrom30
    bcc @at0
    lda #$35
    CALL VecStartObjectAtPlace
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$FE00
    sta OBJ_VY,y
    sep #$20
    .a8
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original PlayListMoveYClear0A9F 71:D506
; WHAT IT DOES: Plays the list at $D531, then moves up or down and is removed at Y high byte $FE (Stage 06's
; overlay).
; HOW: StepObjectFrames, a fall into $D511.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
PlayListMoveYClear0A9F:
.a8
.i8
    rep #$20
    .a16
    lda #.loword((ListD51F_s6+$12))
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames

; @original MoveYClearAtFE0A9F 71:D511
; WHAT IT DOES: Moves by its Y speed and removes the object once its Y high byte is $FE (Stage 06's overlay).
; HOW: ApplyVelocityY, a compare, ClearObject. OBJ_Y's high byte alone is compared (byte data).
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
MoveYClearAtFE0A9F:
.a8
.i8
    CALL VecApplyVelocityY
    txa
    asl a
    tay
    lda OBJ_Y+1,y
    cmp #$FE
    bne @at0
    JUMP VecClearObject
@at0:
    rts

; @original StartHighThenRise0A9F 71:D536
; WHAT IT DOES: State 0 loads the record, moves the object up by $60 and leaves it a Y speed of $FE00; later states
; move it and remove it at Y high byte $FE (Stage 06's overlay).
; HOW: LoadObjectRecord, ApplyVelocityY with $A0, a store; else $D511. OBJ_VY's high byte alone is stored (byte data).
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
StartHighThenRise0A9F:
.a8
.i8
    lda OBJ_STATE,x
    bne MoveYClearAtFE0A9F
    CALL VecLoadObjectRecord
    txa
    asl a
    tay
    lda #$A0
    sta OBJ_VY+1,y
    CALL VecApplyVelocityY
    txa
    asl a
    tay
    lda #$FE
    sta OBJ_VY+1,y
    rts

; @original FacePlayerEvery16_0A9F 71:D57F
; WHAT IT DOES: In the states a table marks, faces the player when OBJ_WORK_I's low four bits are 0 (Stage 06's
; overlay).
; HOW: A table read by the state, an AND, SideOfPlayer.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
FacePlayerEvery16_0A9F:
.a8
.i8
    ldy OBJ_STATE,x
    lda FacePlayerEvery16_0A9FStates,y
    beq @at0
    lda OBJ_WORK_I,x
    and #$0F
    bne @at0
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
@at0:
    rts

; @original State8WhenHit0A9F 71:D5D2
; WHAT IT DOES: Below state 8, when bit 7 of OBJ_HIT_STATUS is set, plays sound $A6 (on the first screen), restarts
; the animation and goes to state 8, substate 0 (Stage 06's overlay).
; HOW: A compare, an AND, SoundIfOnFirstScreen, stores.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object; Y as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
State8WhenHit0A9F:
.a8
.i8
    lda OBJ_STATE,x
    cmp #$08
    bcs @at0
    lda OBJ_HIT_STATUS,x
    and #$80
    beq @at0
    lda #$A6
    CALL VecSoundIfOnFirstScreen
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$08
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at0:
    rts

; @original StartPartsHoldDoors0A9F 71:D621
; WHAT IT DOES: Loads the record with OBJ_WORK_E $50 and sprite flip $80, holds the stage's doors shut
; (StageDoorHeld 1), and starts kinds $37 and $39 in the next two slots (Stage 06's overlay).
; HOW: Stores; ClearObjectInY and StartObjectAtPlace twice.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
StartPartsHoldDoors0A9F:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$50
    sta OBJ_WORK_E,x
    lda #$01
    sta StageDoorHeld
    lda #$80
    sta OBJ_SPRITE_FLIP,x
    txa
    tay
    iny
    CALL VecClearObjectInY
    lda #$37
    CALL VecStartObjectAtPlace
    iny
    CALL VecClearObjectInY
    lda #$39
    JUMP VecStartObjectAtPlace

; @original StateOnWhenNear60_0A9F 71:D647
; WHAT IT DOES: Steps the state on when the player is less than $60 away across (Stage 06's overlay).
; HOW: DistanceXToPlayer, a compare, INC.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
StateOnWhenNear60_0A9F:
.a8
.i8
    CALL VecDistanceXToPlayer
    cmp #$60
    bcs @at0
    inc OBJ_STATE,x
@at0:
    rts

; @original PlayListThenRise0A9F_652 71:D652
; WHAT IT DOES: Plays the list at $D66B; when it ends, clears the sprite flip, takes a Y speed high byte of $FD and
; steps the state on (Stage 06's overlay).
; HOW: StepObjectFrames, stores. OBJ_VY's high byte alone is stored (byte data).
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
PlayListThenRise0A9F_652:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(ListD66B_s6)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    txa
    asl a
    tay
    stz OBJ_SPRITE_FLIP,x
    lda #$FD
    sta OBJ_VY+1,y
    inc OBJ_STATE,x
@at0:
    rts

; @original LandSoundArm0A9F 71:D67E
; WHAT IT DOES: Falls with height $0F; on landing plays sound $4A (on the first screen), turns the hit box on and
; steps the state on (Stage 06's overlay).
; HOW: StopOnLanding, SoundIfOnFirstScreen, stores.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object; Y as the caller set it; C as the caller left it. Exit: A, X, Y and the flags as its last
; instruction or call left them.
LandSoundArm0A9F:
.a8
.i8
    lda #$0F
    CALL VecStopOnLanding
    bcc @at0
    lda #$4A
    CALL VecSoundIfOnFirstScreen
    lda #$02
    sta OBJ_HITBOX_ON,x
    inc OBJ_STATE,x
@at0:
    rts

; @original BounceByListStep0A9F 71:D6AC
; WHAT IT DOES: Plays the list at $D6CC; as each step begins, takes the X speed OBJ_WORK_F chooses and moves
; across, bouncing at walls (Stage 06's overlay).
; HOW: StepObjectFrames' carry, a table read, then $D6C2. OBJ_VX's high byte alone is stored (byte data).
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
BounceByListStep0A9F:
.a8
.i8
    rep #$20
    .a16
    lda #.loword((BounceByListStep0A9FSpeeds+$2))
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bcc JustReturn0A9F
    ldy OBJ_WORK_F,x
    lda BounceByListStep0A9FSpeeds,y
    xba
    txa
    asl a
    tay
    xba
    sta OBJ_VX+1,y

; @original BounceAtWallsHeightF0A9F 71:D6C2
; WHAT IT DOES: Moves across and bounces at walls with a height of $0F (Stage 06's overlay).
; HOW: A store to zProduct mid, BounceAtWalls.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
BounceAtWallsHeightF0A9F:
.a8
.i8
    lda #$0F
    sta <SpriteFlipMask
    CALL BounceAtWalls

; @original JustReturn0A9F 71:D6C9
; WHAT IT DOES: Returns at once (Stage 06's overlay).
; HOW: RTS.
; Entry: nothing in the registers. Exit: A, X, Y and the flags as its last instruction or call left them.
JustReturn0A9F:
.a8
.i8
    rts

; @original ThrowKind38AtFrameC3_0A9F 71:D750
; WHAT IT DOES: Plays the list at $D77C; as frame $C3 begins, plays sound $1A and starts a kind $38 (slot from $30)
; with the object's facing; when the list ends, goes on to the next round (Stage 06's overlay).
; HOW: StepObjectFrames' Z and carry, a compare, FindFreeSlotFrom30; $D78D at the end.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object; Y as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
ThrowKind38AtFrameC3_0A9F:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(ListD77C_s6)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    beq NextRoundToState4_0A9F
    bcc @at0
    lda OBJ_FRAME,x
    cmp #$C3
    bne @at0
    lda #$1A
    CALL VecSoundCommand
    CALL VecFindFreeSlotFrom30
    bcc @at0
    lda #$38
    CALL VecStartObjectAtPlace
    lda OBJ_FACING_LEFT,x
    sta OBJ_FACING_LEFT,y
@at0:
    rts

; @original NextRoundToState4_0A9F 71:D78D
; WHAT IT DOES: Restarts the animation in state 4, steps OBJ_WORK_G on, takes OBJ_WORK_E for it and sets OBJ_WORK_C
; 2 (Stage 06's overlay).
; HOW: OBJ_WORK_G's low two bits index a table; stores.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
NextRoundToState4_0A9F:
.a8
.i8
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$04
    sta OBJ_STATE,x
    inc OBJ_WORK_G,x
    lda OBJ_WORK_G,x
    and #$03
    tay
    lda NextRoundToState4_0A9FWaits,y
    sta OBJ_WORK_E,x
    lda #$02
    sta OBJ_WORK_C,x
    rts

; @original SoundA5ThenSubstateOn0A9F 71:D7B1
; WHAT IT DOES: Plays sound $A5 and steps the substate on (Stage 06's overlay).
; HOW: SoundCommand, INC.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object; Y as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
SoundA5ThenSubstateOn0A9F:
.a8
.i8
    lda #$A5
    CALL VecSoundCommand
    inc OBJ_SUBSTATE,x
    rts

; @original LeapByFacingWithSound0A9F 71:D7FE
; WHAT IT DOES: Plays sound $A5, takes the X speed of its facing and a Y speed of $FA00, sets OBJ_WORK_D $60 and
; steps the substate on (Stage 06's overlay).
; HOW: SoundCommand, a table read by the facing, stores. OBJ_VX (table byte * 256) and OBJ_VY = $FA00 are 16-bit stores.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object; Y as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
LeapByFacingWithSound0A9F:
.a8
.i8
    lda #$A5
    CALL VecSoundCommand
    ldy OBJ_FACING_LEFT,x
    lda LeapByFacingWithSound0A9FSpeeds,y
    xba
    txa
    asl a
    tay
    lda #$00
    rep #$20
    .a16
    sta OBJ_VX,y
    lda #$FA00
    sta OBJ_VY,y
    sep #$20
    .a8
    lda #$60
    sta OBJ_WORK_D,x
    inc OBJ_SUBSTATE,x
    rts

; @original WaitFallLand0AA0 71:D822
; WHAT IT DOES: Counts OBJ_WORK_D down; then plays the list at $D870, stops across once its stage X has high byte 3
; or more and low byte $D0 or more, falls with height $0F, and on landing plays sound $4A, sets OBJ_WORK_C 2,
; restarts the animation and steps the substate on (Stage 06's overlay).
; HOW: DEC; StepObjectFrames; the scroll added to X and two compares; StopOnLanding, SoundCommand. The level X is one 16-bit add (as MoveUntilFarAndPast0A9D); OBJ_VX is cleared as one 16-bit store.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object; Y as the caller set it; D as the caller left it. Exit: A, X, Y and the flags as its last
; instruction or call left them.
WaitFallLand0AA0:
.a8
.i8
    lda OBJ_WORK_D,x
    beq @at0
    dec OBJ_WORK_D,x
    rts
@at0:
    rep #$20
    .a16
    lda #.loword(ListD870_s6)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    txa
    asl a
    tay
    lda ScrollXHiScreen
    xba
    lda ScrollX
    rep #$20
    .a16
    clc
    adc OBJ_X,y
    sep #$20
    .a8
    sta <zTemp00
    xba
    cmp #$03
    bcc @at1
    lda <zTemp00
    cmp #$D0
    bcc @at1
    rep #$20
    .a16
    lda #$0000
    sta OBJ_VX,y
    sep #$20
    .a8
@at1:
    lda #$0F
    CALL VecStopOnLanding
    bcc @at2
    lda #$4A
    CALL VecSoundCommand
    lda #$02
    sta OBJ_WORK_C,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_SUBSTATE,x
@at2:
    rts

; @original PlayListThenNextRound0AA0 71:D885
; WHAT IT DOES: Plays the list at $D896; when it ends, goes on to the next round (Stage 06's overlay).
; HOW: StepObjectFrames, then $D78D.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
PlayListThenNextRound0AA0:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(ListD896_s6)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    jmp NextRoundToState4_0A9F
@at0:
    rts

; @original QuarterWorkEThenState5_0AA0 71:D8BB
; WHAT IT DOES: Plays the list at $D8E6; when it ends, quarters OBJ_WORK_E, restarts the animation in state 5 and
; gives it OBJ_INVULN_TIMER of at least 3 (Stage 06's overlay).
; HOW: StepObjectFrames, two LSRs, stores, a compare.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
QuarterWorkEThenState5_0AA0:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(ListD8E6_s6)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    lsr OBJ_WORK_E,x
    lsr OBJ_WORK_E,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$05
    sta OBJ_STATE,x
    lda OBJ_INVULN_TIMER,x
    cmp #$03
    bcs @at0
    lda #$03
    sta OBJ_INVULN_TIMER,x
@at0:
    rts

; @original LandThenWipe0AA0 71:D8ED
; WHAT IT DOES: Falls with height $0F; in substate 0 plays the list at $D90D and when it ends sets OBJ_WORK_D $50
; and steps the substate on; later substates wipe the VRAM blocks a step a frame (Stage 06's overlay).
; HOW: StopOnLanding, StepObjectFrames; $D926 after.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object; Y as the caller set it; C as the caller left it. Exit: A, X, Y and the flags as its last
; instruction or call left them.
LandThenWipe0AA0:
.a8
.i8
    lda #$0F
    CALL VecStopOnLanding
    lda OBJ_SUBSTATE,x
    bne WipeStepThenOpenDoors0AA0
    rep #$20
    .a16
    lda #.loword(ListD90D_s6)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    lda #$50
    sta OBJ_WORK_D,x
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original WipeStepThenOpenDoors0AA0 71:D926
; WHAT IT DOES: Wipes the VRAM blocks by step OBJ_WORK_J (low six bits) and steps it on; when OBJ_WORK_D runs out,
; removes the object, sets slot $20's OBJ_HIT_TAKEN $FF and lets the doors open (StageDoorHeld 0) (Stage 06's
; overlay).
; HOW: The call at $DB94, INC, DEC, ClearObject, stores.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
WipeStepThenOpenDoors0AA0:
.a8
.i8
    lda OBJ_WORK_J,x
    and #$3F
    jsr WipeVramBlocks0AA0
    inc OBJ_WORK_J,x
    dec OBJ_WORK_D,x
    bne @at0
    CALL VecClearObject
    lda #$FF
    sta OBJ_HIT_TAKEN+32
    stz StageDoorHeld
@at0:
    rts

; @original HopTowardPlayer0AA0 71:D942
; WHAT IT DOES: State 0 loads the record, moves by the X speed of its facing and $D0 up, then takes an X speed
; toward the player that grows with the distance and a Y speed high byte of $FC; later states fly (Stage 06's
; overlay).
; HOW: A table read by the facing, ApplyVelocity; the distance over 32 indexes a word table; NegateVelocityX facing
; left. OBJ_VX and OBJ_VY's high bytes alone are stored first (byte data); then OBJ_VX is a 16-bit copy from the table.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
HopTowardPlayer0AA0:
.a8
.i8
    lda OBJ_STATE,x
    bne FlyListWithGravity0AA0
    CALL VecLoadObjectRecord
    ldy OBJ_FACING_LEFT,x
    lda HopTowardPlayer0AA0FirstSpeeds,y
    xba
    txa
    asl a
    tay
    lda #$D0
    sta OBJ_VY+1,y
    xba
    sta OBJ_VX+1,y
    CALL VecApplyVelocity
    CALL VecDistanceXToPlayer
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda HopTowardPlayer0AA0Speeds,y
    sta OBJ_VX,x
    sep #$20
    .a8
    lda #$FC
    sta OBJ_VY+1,x
    plx
    lda OBJ_FACING_LEFT,x
    beq @at0
    CALL VecNegateVelocityX
@at0:
    rts

; @original FlyListWithGravity0AA0 71:D991
; WHAT IT DOES: Plays the list at $D9A2 and moves with gravity (Stage 06's overlay).
; HOW: StepObjectFrames, ApplyGravityUnlimited, ApplyVelocity.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
FlyListWithGravity0AA0:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(ListD9A2_s6)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    CALL VecApplyGravityUnlimited
    JUMP VecApplyVelocity

; @original FollowKind36HitBox0AA0 71:D9BB
; WHAT IT DOES: State 0 loads the record. Later, while the slot before holds kind $36, copies its OBJ_WORK_C,
; OBJ_WORK_B, hit box switch, facing and place, and takes the hit box of its frame $AD to $CC (none from $CD);
; otherwise removes itself (Stage 06's overlay).
; HOW: Copies from X - 1, CopyObjectPlaceBack; four times the frame less $AD indexes four-byte records.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
FollowKind36HitBox0AA0:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    JUMP VecLoadObjectRecord
@at0:
    lda OBJ_KIND-1,x
    cmp #$36
    beq @at1
    JUMP VecClearObject
@at1:
    lda OBJ_WORK_C-1,x
    sta OBJ_WORK_C,x
    lda OBJ_WORK_B-1,x
    sta OBJ_WORK_B,x
    lda OBJ_HITBOX_ON-1,x
    sta OBJ_HITBOX_ON,x
    lda OBJ_FACING_LEFT-1,x
    sta OBJ_FACING_LEFT,x
    txa
    tay
    dey
    CALL VecCopyObjectPlaceBack
    lda OBJ_FRAME-1,x
    cmp #$CD
    bcc @at2
    stz OBJ_HITBOX_HALF_W,x
    stz OBJ_HITBOX_HALF_H,x
    rts
@at2:
    sec
    sbc #$AD
    asl a
    asl a
    tay
    lda FollowKind36HitBox0AA0Boxes,y
    sta OBJ_HITBOX_DX,x
    lda FollowKind36HitBox0AA0Boxes+1,y
    sta OBJ_HITBOX_DY,x
    lda FollowKind36HitBox0AA0Boxes+2,y
    sta OBJ_HITBOX_HALF_W,x
    lda FollowKind36HitBox0AA0Boxes+3,y
    sta OBJ_HITBOX_HALF_H,x
    rts

; @original FollowTwoBackOrHandOff0AA0 71:DAB4
; WHAT IT DOES: When the slot two before is in state 8, starts a kind $39 (slot from $50) in state 2 with
; OBJ_WORK_E $A0 and the object's facing, and removes the object; otherwise, for that slot's frames $AD to $CC,
; takes its place and facing, moves by the frame's offset (X reversed facing left) and lets the player touch it
; (Stage 06's overlay).
; HOW: A compare; FindFreeSlotFrom50; twice the frame less $AD indexes two-byte records; CopyObjectPlaceBack,
; ApplyVelocity, ContactWithPlayer with a $11 by $1D box. The speed high bytes alone are stored and negated (byte data).
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
FollowTwoBackOrHandOff0AA0:
.a8
.i8
    lda OBJ_STATE-2,x
    cmp #$08
    bne @at0
    CALL VecFindFreeSlotFrom50
    bcs @lb3198
    jmp @at1
@lb3198:
    lda #$39
    CALL VecStartObjectAtPlace
    lda #$A0
    sta OBJ_WORK_E,y
    lda OBJ_FACING_LEFT,x
    sta OBJ_FACING_LEFT,y
    lda #$02
    sta OBJ_STATE,y
    JUMP VecClearObject
@at0:
    lda OBJ_FRAME-2,x
    cmp #$CD
    bcs @at1
    sec
    sbc #$AD
    asl a
    tay
    phx
    txa
    asl a
    tax
    lda FollowTwoBackOrHandOff0AA0Offsets,y
    sta OBJ_VX+1,x
    lda FollowTwoBackOrHandOff0AA0Offsets+1,y
    sta OBJ_VY+1,x
    plx
    lda OBJ_FACING_LEFT-2,x
    sta OBJ_FACING_LEFT,x
    beq @at2
    phx
    txa
    asl a
    tax
    lda OBJ_VX+1,x
    eor #$FF
    inc a
    sta OBJ_VX+1,x
    plx
@at2:
    txa
    tay
    dey
    dey
    CALL VecCopyObjectPlaceBack
    CALL VecApplyVelocity
    lda #$11
    sta <zTemp08
    lda #$1D
    sta <zTemp09
    CALL ContactWithPlayer
@at1:
    rts

; @original BounceToRest0AA0 71:DB57
; WHAT IT DOES: Shows frame $D6 and counts OBJ_WORK_E down (on zero steps the state on); falls with height 0 and on
; each landing bounces with the Y speed of OBJ_WORK_D, stepping it on up to 6 (Stage 06's overlay).
; HOW: DEC; StopOnLanding; twice OBJ_WORK_D indexes a word table. OBJ_VY is one 16-bit copy from the table.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object; Y as the caller set it; C as the caller left it. Exit: A, X, Y and the flags as its last
; instruction or call left them.
BounceToRest0AA0:
.a8
.i8
    lda #$D6
    sta OBJ_FRAME,x
    dec OBJ_WORK_E,x
    bne @at0
    inc OBJ_STATE,x
    rts
@at0:
    lda #$00
    CALL VecStopOnLanding
    bcc @at1
    lda OBJ_WORK_D,x
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda BounceToRest0AA0Speeds,y
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    cpy #$0C
    beq @at1
    inc OBJ_WORK_D,x
@at1:
    rts

; @original WipeVramBlocks0AA0 71:DB94
; WHAT IT DOES: Clears one bit, in one of every four words, of each of ten blocks of $40 VRAM words, as the step in
; A chooses (Stage 06's overlay).
; HOW: The mask from $DBA3, then $DBCE for blocks 0 to 9.
; Entry: A the step: bits 4-5 the word of four, bits 0-3 the bit. Exit: A, X, Y and the flags as its last
; instruction or call left them.
WipeVramBlocks0AA0:
.a8
.i8
    phx
    jsr WipeMaskForStep0AA0
    CLX_KEEP
@at0:
    jsr WipeVramBlock0AA0
    inx
    cpx #$0A
    bcc @at0
    plx
    rts

; @original WipeMaskForStep0AA0 71:DBA3
; WHAT IT DOES: Splits the step in A into the word of four (zTemp00, from its top four bits) and a mask with every
; bit set but the one its low four bits name (zTemp01:zTemp02) (Stage 06's overlay).
; HOW: LSRs, then a loop of 16-bit shifts and an EOR.
; Entry: A the step. Exit: zTemp00 the word of four; zTemp01:zTemp02 the mask.
WipeMaskForStep0AA0:
.a8
.i8
    pha
    lsr a
    lsr a
    lsr a
    lsr a
    sta <zTemp00
    pla
    and #$0F
    sta <zTemp03
    lda #$01
    sta <zTemp01
    stz <zTemp02
@at1:
    lda <zTemp03
    beq @at0
    asl <zTemp01
    rol <zTemp02
    dec <zTemp03
    bra @at1
@at0:
    lda <zTemp01
    eor #$FF
    sta <zTemp01
    lda <zTemp02
    eor #$FF
    sta <zTemp02
    rts

; @original WipeVramBlock0AA0 71:DBCE
; WHAT IT DOES: Points at VRAM block X and wipes its $40 words with the mask (Stage 06's overlay).
; HOW: Twice X indexes a word table into zBiosC; then $DBF3.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the block; zTemp00 and zTemp01:zTemp02 as $DBA3 left them. Exit: A, X, Y and the flags as its last
; instruction or call left them.
WipeVramBlock0AA0:
.a8
.i8
    txa
    asl a
    tay
    lda WipeVramBlock0AA0Addresses,y
    sta <zBiosCl
    lda WipeVramBlock0AA0Addresses+1,y
    sta <zBiosCh
    CALL MaskVramWords0AA0
    rts

; @original HitCheckThenRunState0AA0 71:DCBD
; WHAT IT DOES: Goes to state 4 when hit twice or more, then runs the routine of the object's state (Stage 06's
; overlay).
; HOW: State4WhenHitTwice0AA0; a jump table by the state.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
HitCheckThenRunState0AA0:
.a8
.i8
    CALL State4WhenHitTwice0AA0
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda HitCheckThenRunState0AA0States,y
    sta <zTemp00
    sep #$20
    .a8
    xba
    jmp (zTemp00)

; @original PlayListThenArm0AA0 71:DD06
; WHAT IT DOES: Plays the list at $DD22; when it ends, turns the hit box on, restarts the animation and steps the
; state on (Stage 06's overlay).
; HOW: StepObjectFrames, stores.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
PlayListThenArm0AA0:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(ListDD22_s6)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    lda #$02
    sta OBJ_HITBOX_ON,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_STATE,x
@at0:
    rts

; @original TurnTowardPlayerSpeedUp0AA0 71:DD2D
; WHAT IT DOES: Plays the list at $DD89, faces the player, turns its angle (OBJ_WORK_E) one step toward the player,
; speeds OBJ_WORK_F:G up by 4 a frame to $0180 and moves (Stage 06's overlay).
; HOW: AngleToPlayer, TurnAngleToward, a 16-bit add, SetVelocityFromAngle, ApplyVelocity.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
TurnTowardPlayerSpeedUp0AA0:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(ListDD89_s6)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
    CALL VecAngleToPlayer
    pha
    lda #$01
    sta <zTemp00
    lda OBJ_WORK_E,x
    sta <zTemp01
    pla
    sta <zTemp02
    CALL VecTurnAngleToward
    sta OBJ_WORK_E,x
    lda OBJ_WORK_F,x
    cmp #$01
    bcc @at0
    lda OBJ_WORK_G,x
    cmp #$80
    bcs @at1
@at0:
    lda OBJ_WORK_G,x
    clc
    adc #$04
    sta OBJ_WORK_G,x
    lda OBJ_WORK_F,x
    adc #$00
    sta OBJ_WORK_F,x
@at1:
    lda OBJ_WORK_F,x
    sta <zTemp01
    lda OBJ_WORK_G,x
    sta <zTemp00
    lda OBJ_WORK_E,x
    CALL VecSetVelocityFromAngle
    CALL VecApplyVelocity
    rts

; @original BackAwayFromPlayer0AA0 71:DD92
; WHAT IT DOES: Substate 0 aims away from the player at a speed of $0180 for $14 frames and steps the substate on;
; later moves that way and, when the count runs out, goes to state 3 with the speed 0 (Stage 06's overlay).
; HOW: AngleToPlayer plus $80, stores; SetVelocityFromAngle, ApplyVelocity, DEC.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
BackAwayFromPlayer0AA0:
.a8
.i8
    lda OBJ_SUBSTATE,x
    bne @at0
    CALL VecAngleToPlayer
    clc
    adc #$80
    sta OBJ_WORK_E,x
    lda #$01
    sta OBJ_WORK_F,x
    lda #$80
    sta OBJ_WORK_G,x
    lda #$14
    sta OBJ_WORK_H,x
    inc OBJ_SUBSTATE,x
    rts
@at0:
    lda OBJ_WORK_F,x
    sta <zTemp01
    lda OBJ_WORK_G,x
    sta <zTemp00
    lda OBJ_WORK_E,x
    CALL VecSetVelocityFromAngle
    CALL VecApplyVelocity
    dec OBJ_WORK_H,x
    bne @at1
    lda #$03
    sta OBJ_STATE,x
    stz OBJ_WORK_F,x
    stz OBJ_WORK_G,x
@at1:
    rts

