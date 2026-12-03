; The overlays' jump-by-state and jump-by-phase routines: asm/rondo/object/jump_tables_b.s converted for the SA-1. The original
; reads a handler's address from a table by the object's state (or substate) doubled and jumps through zTemp00-01; the port
; reads the same table from the disc at build time with every address less one (the RTS dispatch) and returns to it, without
; leaving the address in zTemp00-01. A table word that names no routine of the listing is a name NoRoutine<scene>_<address>.
; Conventions: snes/game/CONVENTIONS.md, snes/game/player_input.s's head.

.p816
.include "state.inc"

.export JumpByPhaseTable05CB680, JumpByStateTable088A37F, JumpByStateTable088A661, JumpByPhaseTable088B26F
.export JumpByPhaseTable088B5B9, JumpByStateTable088B7FF, JumpByPhaseTable09EB431, JumpByStateTable09EC223
.export JumpByPhaseTable0B4C1DC, JumpByStateTable0B4D013, JumpByStateTable0B4D0FF, JumpByStateTable0CAC7BE
.export JumpByPhaseTable0E0B389, JumpByStateTable0E0C5C0, JumpByStateTable0EBB063, JumpByStateTable0EBB154
.export JumpByStateTable0EBB38A, JumpByStateTable0EBD7F7, JumpByPhaseTable0EBE210, JumpByPhaseTable0EBE49E
.export JumpByPhaseTable0EBE6D8, JumpByPhaseTable0EBF21A, JumpByStateTable0EC03A3, JumpByPhaseTable0F6B633
.export JumpByPhaseTable101B662, JumpByPhaseTable101B76D, JumpByPhaseTable101C381, JumpByStateTable101C52B
.export JumpByPhaseTable101D46A, JumpByStateTable101E094, JumpByPhaseTable101E236, JumpByStateTable101F675
.export JumpByStateTable10CB26D, JumpByPhaseTable10CB2AB, JumpByPhaseTable10CB65E, JumpByPhaseTable10CC4E1
.export JumpByStateTable10CD019, JumpByStateTable10CD319, JumpByStateTable117B2E6, JumpByPhaseTable117B673
.export JumpByPhaseTable117C7E2, JumpByPhaseTable117D052, JumpByStateTable117D4F7, JumpByPhaseTable117D5E3
.export JumpByStateTable117D7EB, JumpByStateTable117E11D, JumpByStateTable117F13A, JumpByStateTable117F278
.export JumpByPhaseTable117F3A6, JumpByPhaseTable117F4BC, JumpByPhaseTable117F67C, JumpByStateTable117F7C7
.export JumpByStateTable12D04CD, JumpByStateTable12DA71E, JumpByStateTable12DA793, JumpByStateTable12DB120
.export JumpByStateTable12DB2AC, JumpByPhaseTable12DB533, JumpByPhaseTable12DB772, JumpByStateTable12DC388
.export JumpByPhaseTable12DC526, JumpByStateTable12DD199, JumpByPhaseTable12DD534, JumpByPhaseTable12DE3D2
.export JumpByPhaseTable12DE5E8, JumpByStateTable13FB13D, JumpByStateTable13FB366, JumpByPhaseTable13FB3A0
.export JumpByPhaseTable13FB70F, JumpByPhaseTable13FC3DF, JumpByPhaseTable13FC779, JumpByPhaseTable13FD1E2
.export JumpByStateTable13FD2B6, JumpByStateTable161B1C6, JumpByPhaseTable161C134, JumpByPhaseTable161C4B0
.export JumpByPhaseTable161D1DB, JumpByPhaseTable161D366, JumpByPhaseTable161D6E7, JumpByStateTable161E257
.export JumpByStateTable161F3E3, JumpByStateTable161F5C0, JumpByPhaseTable16CB226, JumpByPhaseTable16CB539
.export JumpByStateTable16CB76A, JumpByStateTable16CC06E, JumpByStateTable16CC36D, JumpByStateTable16CC3F4
.export JumpByStateTable18DB1AE, JumpByPhaseTable18DB1E9, JumpByPhaseTable18DB463, JumpByPhaseTable18DB5AF
.export JumpByPhaseTable18DC1A1, JumpByStateTable18DD134

.export NoRoutine24_B6C1, NoRoutine39_BA56, NoRoutine60_B14E, NoRoutine60_B19D, NoRoutine60_B1A7, NoRoutine72_C937, NoRoutine75_9D67, NoRoutine75_9D71, NoRoutine75_9DAF, NoRoutine75_9DD6, NoRoutine81_D627, NoRoutine81_D631
.export LeapByFacing117F_p26, LoadFrameByArg12D0_pF, LoadFrameByStep0EBB_p10, LoadThenClearBuffer18DD_pC, RideWaterThrowing09EB_at0, RiseThenCueMusic_at0
.segment "CODE"
.a8
.i8

; @original JumpByPhaseTable05CB680 70:B680
; WHAT IT DOES: Goes to the code a table at $B692 names for the object's OBJ_SUBSTATE (Secret stage 02's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByPhaseTable05CB680Table: a handler's address per OBJ_SUBSTATE value
; @disc load scene 24
; @disc rets JumpByPhaseTable05CB680Table 70:B692 7 pick=B6A0:ClearPairAndStop05CB,B6C1:NoRoutine24_B6C1,B6D0:StopAndFlag05CB,B6F2:SoundThenSubstate05CB_6F2,B734:ListThenWait05CB,B756:SinkThrowThenFall05CB,B7EF:FallDissolvingThenBecome22_05CB
JumpByPhaseTable05CB680:
.a8
.i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByPhaseTable05CB680Table,y
    pha
    sep #$20
.a8
    rts

; @original JumpByStateTable088A37F 70:AB7F
; WHAT IT DOES: Goes to the code a table at $AB91 names for the object's state (Secret stage 04's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByStateTable088A37FTable: a handler's address per OBJ_STATE value
; @disc load scene 33
; @disc rets JumpByStateTable088A37FTable 70:AB91 5 pick=40D2:VecLoadObjectRecord,AB9B:FrameBySideThenTimerOnScroll,ABB8:IntroList088A,AC00:StepListACB2ThenNextOnScreen,AC1E:StartListSoundThenSpawn20
JumpByStateTable088A37F:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByStateTable088A37FTable,y
    pha
    sep #$20
.a8
    rts

; @original JumpByStateTable088A661 70:AE61
; WHAT IT DOES: Goes to the code a table at $AE73 names for the object's state (Secret stage 04's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByStateTable088A661Table: a handler's address per OBJ_STATE value
; @disc load scene 33
; @disc rets JumpByStateTable088A661Table 70:AE73 19 pick=AE99:LoadThenStartFiveFromTable,AEDF:FallOrRun088A,AF03:FrameLandCall088A,AF24:SetFrameThenCountToNext,AF37:NearElsePatrol088A,B016:FarElsePatrol088B,B031:ToState5WhenSlot2Ready088B,B044:CheckPlayerThenStepListIndex08,B06C:JumpByPhaseTable088B06C,B0D3:RandomRowThenFall088B,B179:CircleOrChoose088B,B26F:JumpByPhaseTable088B26F,B2E1:BouncingOrb088B,B37A:LeapThenLand088B,B396:AimByPlayerSide088B,B3F2:AimAtPlayerAcross088B,B482:JumpByPhaseKeepingPoint088B482,B584:HopAtPlayer088B,B5B9:JumpByPhaseTable088B5B9
JumpByStateTable088A661:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByStateTable088A661Table,y
    pha
    sep #$20
.a8
    rts

; @original JumpByPhaseTable088B26F 70:B26F
; WHAT IT DOES: Goes to the code a table at $B281 names for the object's OBJ_SUBSTATE (Secret stage 04's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByPhaseTable088B26FTable: a handler's address per OBJ_SUBSTATE value
; @disc load scene 33
; @disc rets JumpByPhaseTable088B26FTable 70:B281 2 pick=B285:SoundThenAimRandomLength,B2AF:FallWithRow6_088B
JumpByPhaseTable088B26F:
.a8
.i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByPhaseTable088B26FTable,y
    pha
    sep #$20
.a8
    rts

; @original JumpByPhaseTable088B5B9 70:B5B9
; WHAT IT DOES: Goes to the code a table at $B5CB names for the object's OBJ_SUBSTATE (Secret stage 04's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByPhaseTable088B5B9Table: a handler's address per OBJ_SUBSTATE value
; @disc load scene 33
; @disc rets JumpByPhaseTable088B5B9Table 70:B5CB 5 pick=B5D5:LandAtB5_088B,B5FC:StartWhenSlot18Ready088B,B60F:DotsUntil37_088B,B630:WhenSlot20Ready088B,B640:DotsUntilB7ThenHand088B
JumpByPhaseTable088B5B9:
.a8
.i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByPhaseTable088B5B9Table,y
    pha
    sep #$20
.a8
    rts

; @original JumpByStateTable088B7FF 70:B7FF
; WHAT IT DOES: Goes to the code a table at $B811 names for the object's state (Secret stage 04's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByStateTable088B7FFTable: a handler's address per OBJ_STATE value
; @disc load scene 33
; @disc rets JumpByStateTable088B7FFTable 70:B811 3 pick=B817:LoadSpeedByWorkD088C,B835:CountDown088C_035,B843:BobThenClear088C
JumpByStateTable088B7FF:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByStateTable088B7FFTable,y
    pha
    sep #$20
.a8
    rts

; @original JumpByPhaseTable09EB431 70:B431
; WHAT IT DOES: Goes to the code a table at $B443 names for the object's OBJ_SUBSTATE (Secret stage 05's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByPhaseTable09EB431Table: a handler's address per OBJ_SUBSTATE value
; @disc load scene 39
; @disc rets JumpByPhaseTable09EB431Table 70:B443 3 pick=B449:SoundA0AndSink09EB,B465:RideWaterThrowing09EB,B4AA:RideWaterThrowing09EB_at0
JumpByPhaseTable09EB431:
.a8
.i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByPhaseTable09EB431Table,y
    pha
    sep #$20
.a8
    rts

; @original JumpByStateTable09EC223 70:BA23
; WHAT IT DOES: Goes to the code a table at $BA35 names for the object's state (Secret stage 05's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByStateTable09EC223Table: a handler's address per OBJ_STATE value
; @disc load scene 39
; @disc rets JumpByStateTable09EC223Table 70:BA35 3 pick=BA3B:LoadByPieceSlot09EC,BA56:NoRoutine39_BA56,BA5F:FallThenClearOffScreen09EC
JumpByStateTable09EC223:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByStateTable09EC223Table,y
    pha
    sep #$20
.a8
    rts

; @original JumpByPhaseTable0B4C1DC 70:B9DC
; WHAT IT DOES: Goes to the code a table at $B9EE names for the object's OBJ_SUBSTATE (Secret stage 06's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByPhaseTable0B4C1DCTable: a handler's address per OBJ_SUBSTATE value
; @disc load scene 45
; @disc rets JumpByPhaseTable0B4C1DCTable 70:B9EE 4 pick=B9F6:ChargeThenBrake0B4C,BA43:MoveStopAtWall0B4C,BA73:SpitThenLeapByFacing0B4C,BAE1:ListThenState5When0B4C
JumpByPhaseTable0B4C1DC:
.a8
.i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByPhaseTable0B4C1DCTable,y
    pha
    sep #$20
.a8
    rts

; @original JumpByStateTable0B4D013 71:C013
; WHAT IT DOES: Goes to the code a table at $C025 names for the object's state (Secret stage 06's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByStateTable0B4D013Table: a handler's address per OBJ_STATE value
; @disc load scene 45
; @disc rets JumpByStateTable0B4D013Table 71:C025 3 pick=40D2:VecLoadObjectRecord,C02B:StartOnSlot16Frame0B4D,C03B:WaterByLeader0B4D
JumpByStateTable0B4D013:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByStateTable0B4D013Table,y
    pha
    sep #$20
.a8
    rts

; @original JumpByStateTable0B4D0FF 71:C0FF
; WHAT IT DOES: Goes to the code a table at $C111 names for the object's state (Secret stage 06's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByStateTable0B4D0FFTable: a handler's address per OBJ_STATE value
; @disc load scene 45
; @disc rets JumpByStateTable0B4D0FFTable 71:C111 2 pick=C115:LoadFrame4DWait0B4D_115,C13F:CountThenStart21_0B4D
JumpByStateTable0B4D0FF:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByStateTable0B4D0FFTable,y
    pha
    sep #$20
.a8
    rts

; @original JumpByStateTable0CAC7BE 70:BFBE
; WHAT IT DOES: Goes to the code a table at $BFD0 names for the object's state (Secret stage 07's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByStateTable0CAC7BETable: a handler's address per OBJ_STATE value
; @disc load scene 51
; @disc rets JumpByStateTable0CAC7BETable 70:BFD0 3 pick=BFD6:LoadOnCircle0CAC,C00D:ListByWorkDThenSlot16_0CAD,C03A:CircleFromCentre0CAD
JumpByStateTable0CAC7BE:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByStateTable0CAC7BETable,y
    pha
    sep #$20
.a8
    rts

; @original JumpByPhaseTable0E0B389 70:B389
; WHAT IT DOES: Goes to the code a table at $B39B names for the object's OBJ_SUBSTATE (Secret stage 08's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByPhaseTable0E0B389Table: a handler's address per OBJ_SUBSTATE value
; @disc load scene 57
; @disc rets JumpByPhaseTable0E0B389Table 70:B39B 10 pick=B3AF:ChooseAttack0E0B,B42E:LungeFromList0E0B,B472:ListThenLeapByDistance0E0B,B4E9:ListLandSounds0E0B,B51C:StepListB53CToState5,B543:SetRasterSpawnThenStepList,B5A8:ListShootAtFrame3B_0E0B,B5DD:NextPhaseUnlessKind25,B5E8:StepListB5FEToState4,B605:DripShootAndWater0E0B
JumpByPhaseTable0E0B389:
.a8
.i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByPhaseTable0E0B389Table,y
    pha
    sep #$20
.a8
    rts

; @original JumpByStateTable0E0C5C0 70:BDC0
; WHAT IT DOES: Goes to the code a table at $BDD2 names for the object's state (Secret stage 08's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByStateTable0E0C5C0Table: a handler's address per OBJ_STATE value
; @disc load scene 57
; @disc rets JumpByStateTable0E0C5C0Table 70:BDD2 3 pick=BDD8:LoadShardByArg0E0C,BE89:BounceOnFloor0E0C,BED8:SpawnThenClearUnless23_0E0C
JumpByStateTable0E0C5C0:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByStateTable0E0C5C0Table,y
    pha
    sep #$20
.a8
    rts

; @original JumpByStateTable0EBB063 70:B063
; WHAT IT DOES: Goes to the code a table at $B075 names for the object's state (Stage 09's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByStateTable0EBB063Table: a handler's address per OBJ_STATE value
; @disc load scene 60
; @disc rets JumpByStateTable0EBB063Table 70:B075 7 pick=B083:LoadFrameByStep0EBB,B093:LoadFrameByStep0EBB_p10,B098:DoorWithSecret0EBB,B103:SoundWhenRouteTwo0EBB,B117:CountedDrift0EBB,B12F:StartByRoute0EBB,B14E:NoRoutine60_B14E
JumpByStateTable0EBB063:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByStateTable0EBB063Table,y
    pha
    sep #$20
.a8
    rts

; @original JumpByStateTable0EBB154 70:B154
; WHAT IT DOES: Goes to the code a table at $B166 names for the object's state (Stage 09's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByStateTable0EBB154Table: a handler's address per OBJ_STATE value
; @disc load scene 60
; @disc rets JumpByStateTable0EBB154Table 70:B166 5 pick=40D2:VecLoadObjectRecord,B172:StruckDoor0EBB,B19D:NoRoutine60_B19D,B1A7:NoRoutine60_B1A7,B1C6:RouteAfterDoor0EBB
JumpByStateTable0EBB154:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByStateTable0EBB154Table,y
    pha
    sep #$20
.a8
    rts

; @original JumpByStateTable0EBB38A 70:B38A
; WHAT IT DOES: Goes to the code a table at $B39C names for the object's state (Stage 09's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByStateTable0EBB38ATable: a handler's address per OBJ_STATE value
; @disc load scene 60
; @disc rets JumpByStateTable0EBB38ATable 70:B39C 3 pick=B3A2:LoadWithStage4Setup0EBB,B3CD:FallToPushLine0EBB,B3FC:RunBell0EBB
JumpByStateTable0EBB38A:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByStateTable0EBB38ATable,y
    pha
    sep #$20
.a8
    rts

; @original JumpByStateTable0EBD7F7 71:C7F7
; WHAT IT DOES: Goes to the code a table at $C809 names for the object's state (Stage 09's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByStateTable0EBD7F7Table: a handler's address per OBJ_STATE value
; @disc load scene 60
; @disc rets JumpByStateTable0EBD7F7Table 71:C809 6 pick=C815:LoadAttrByArg0EBE,C826:ListFaceThenNear0EBE,C84B:RideSourceOrState5_0EBE,C875:FaceThenChoose0EBE,C907:SpeedByFacingAndStep0EBE,C95E:FrameByRiseThenLand0EBE
JumpByStateTable0EBD7F7:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByStateTable0EBD7F7Table,y
    pha
    sep #$20
.a8
    rts

; @original JumpByPhaseTable0EBE210 71:CA10
; WHAT IT DOES: Goes to the code a table at $CA22 names for the object's OBJ_SUBSTATE (Stage 09's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByPhaseTable0EBE210Table: a handler's address per OBJ_SUBSTATE value
; @disc load scene 60
; @disc rets JumpByPhaseTable0EBE210Table 71:CA22 2 pick=CA26:PacingDiver0EBE,CB12:StopOnLandingThen0EBE_312
JumpByPhaseTable0EBE210:
.a8
.i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByPhaseTable0EBE210Table,y
    pha
    sep #$20
.a8
    rts

; @original JumpByPhaseTable0EBE49E 71:CC9E
; WHAT IT DOES: Goes to the code a table at $CCB0 names for the object's OBJ_SUBSTATE (Stage 09's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByPhaseTable0EBE49ETable: a handler's address per OBJ_SUBSTATE value
; @disc load scene 60
; @disc rets JumpByPhaseTable0EBE49ETable 71:CCB0 3 pick=CCB6:AnimateThenLeapAcross0EBE,CCE7:NextSubstateOnLanding0EBE,CCF2:AnimateThenStateThree0EBE
JumpByPhaseTable0EBE49E:
.a8
.i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByPhaseTable0EBE49ETable,y
    pha
    sep #$20
.a8
    rts

; @original JumpByPhaseTable0EBE6D8 71:CED8
; WHAT IT DOES: Goes to the code a table at $CEEA names for the object's OBJ_SUBSTATE (Stage 09's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByPhaseTable0EBE6D8Table: a handler's address per OBJ_SUBSTATE value
; @disc load scene 60
; @disc rets JumpByPhaseTable0EBE6D8Table 71:CEEA 6 pick=CEF6:FacePlayerThenPickPhase,CF1E:LeapByPlayerDistance,CF68:StepListByPhaseThenLand,CFB9:CountDownThenClearPhase,CFC2:ListThenStep0EBE_7C2,CFDC:ListThenStep0EBE_7DC
JumpByPhaseTable0EBE6D8:
.a8
.i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByPhaseTable0EBE6D8Table,y
    pha
    sep #$20
.a8
    rts

; @original JumpByPhaseTable0EBF21A 71:D21A
; WHAT IT DOES: Goes to the code a table at $D22C names for the object's OBJ_SUBSTATE (Stage 09's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByPhaseTable0EBF21ATable: a handler's address per OBJ_SUBSTATE value
; @disc load scene 60
; @disc rets JumpByPhaseTable0EBF21ATable 71:D22C 4 pick=D234:TurnBackAtRandom0EBF,D2DE:RunThenNewCourse0EBF,D308:SwoopAndClimb0EBF,D3B5:FlyTillLevel0EBF
JumpByPhaseTable0EBF21A:
.a8
.i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByPhaseTable0EBF21ATable,y
    pha
    sep #$20
.a8
    rts

; @original JumpByStateTable0EC03A3 71:DBA3
; WHAT IT DOES: Goes to the code a table at $DBB5 names for the object's state (Stage 09's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByStateTable0EC03A3Table: a handler's address per OBJ_STATE value
; @disc load scene 60
; @disc rets JumpByStateTable0EC03A3Table 71:DBB5 7 pick=DBC3:LoadThenSet0EC0_3C3,DBCC:SwitchPlatform0EC0,DC1D:PointCallThenCount0EC0,DC36:StepThenCarry0EC0,DD9F:ReleaseOnStateChange0EC0,DDF6:PlatformUnlessCaught0EC0
JumpByStateTable0EC03A3:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByStateTable0EC03A3Table,y
    pha
    sep #$20
.a8
    rts

; @original JumpByPhaseTable0F6B633 70:B633
; WHAT IT DOES: Goes to the code a table at $B645 names for the object's OBJ_SUBSTATE (Secret stage 09's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByPhaseTable0F6B633Table: a handler's address per OBJ_SUBSTATE value
; @disc load scene 63
; @disc rets JumpByPhaseTable0F6B633Table 70:B645 2 pick=B64B:RiseOrCircle0F6B,B6D4:SevenFromFrame2_0F6B
JumpByPhaseTable0F6B633:
.a8
.i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByPhaseTable0F6B633Table,y
    pha
    sep #$20
.a8
    rts

; @original JumpByPhaseTable101B662 70:B662
; WHAT IT DOES: Goes to the code a table at $B674 names for the object's OBJ_SUBSTATE (Stage 0A's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByPhaseTable101B662Table: a handler's address per OBJ_SUBSTATE value
; @disc load scene 66
; @disc rets JumpByPhaseTable101B662Table 70:B674 3 pick=B67A:LandTwiceThenChoose101B,B696:LandThenChoose101B
JumpByPhaseTable101B662:
.a8
.i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByPhaseTable101B662Table,y
    pha
    sep #$20
.a8
    rts

; @original JumpByPhaseTable101B76D 70:B76D
; WHAT IT DOES: Goes to the code a table at $B77F names for the object's OBJ_SUBSTATE (Stage 0A's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByPhaseTable101B76DTable: a handler's address per OBJ_SUBSTATE value
; @disc load scene 66
; @disc rets JumpByPhaseTable101B76DTable 70:B77F 2 pick=B783:WakeBeforeLevelX101B,B7CC:LandThenRestart101B
JumpByPhaseTable101B76D:
.a8
.i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByPhaseTable101B76DTable,y
    pha
    sep #$20
.a8
    rts

; @original JumpByPhaseTable101C381 70:BB81
; WHAT IT DOES: Goes to the code a table at $BB93 names for the object's OBJ_SUBSTATE (Stage 0A's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByPhaseTable101C381Table: a handler's address per OBJ_SUBSTATE value
; @disc load scene 66
; @disc rets JumpByPhaseTable101C381Table 70:BB93 4 pick=BB9B:PickNextSubstate101C,BBDA:ListSpawnTwice101C,BC6F:ListSpawnOrEnd101C,BCC6:ListSpawnOrFrame101C
JumpByPhaseTable101C381:
.a8
.i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByPhaseTable101C381Table,y
    pha
    sep #$20
.a8
    rts

; @original JumpByStateTable101C52B 70:BD2B
; WHAT IT DOES: Goes to the code a table at $BD3D names for the object's state (Stage 0A's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByStateTable101C52BTable: a handler's address per OBJ_STATE value
; @disc load scene 66
; @disc rets JumpByStateTable101C52BTable 70:BD3D 4 pick=BD45:LoadShotByArg101C,BD80:FlyUntilHit101C,BDDF:FollowSlotZeroFor101C,BDF9:FallAndScatter101C
JumpByStateTable101C52B:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByStateTable101C52BTable,y
    pha
    sep #$20
.a8
    rts

; @original JumpByPhaseTable101D46A 71:C46A
; WHAT IT DOES: Goes to the code a table at $C47C names for the object's OBJ_SUBSTATE (Stage 0A's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByPhaseTable101D46ATable: a handler's address per OBJ_SUBSTATE value
; @disc load scene 66
; @disc rets JumpByPhaseTable101D46ATable 71:C47C 2 pick=C480:CloseDoorOnScreen7_101D,C4B0:ListThenHittable101D
JumpByPhaseTable101D46A:
.a8
.i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByPhaseTable101D46ATable,y
    pha
    sep #$20
.a8
    rts

; @original JumpByStateTable101E094 71:C894
; WHAT IT DOES: Goes to the code a table at $C8A6 names for the object's state (Stage 0A's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByStateTable101E094Table: a handler's address per OBJ_STATE value
; @disc load scene 66
; @disc rets JumpByStateTable101E094Table 71:C8A6 6 pick=C8B2:StartLeaderAndTrail101E,C8F0:LandThenWake101E,C924:StalkNear101E,CA07:RetreatFar101E,CA36:JumpByPhaseTable101E236,CB6C:StartRowAndClear101E
JumpByStateTable101E094:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByStateTable101E094Table,y
    pha
    sep #$20
.a8
    rts

; @original JumpByPhaseTable101E236 71:CA36
; WHAT IT DOES: Goes to the code a table at $CA48 names for the object's OBJ_SUBSTATE (Stage 0A's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByPhaseTable101E236Table: a handler's address per OBJ_SUBSTATE value
; @disc load scene 66
; @disc rets JumpByPhaseTable101E236Table 71:CA48 3 pick=CA4E:RestartAndCountWorkN101E,CA6B:TurnThenTrail101E,CADB:BobWhileList101E
JumpByPhaseTable101E236:
.a8
.i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByPhaseTable101E236Table,y
    pha
    sep #$20
.a8
    rts

; @original JumpByStateTable101F675 71:D675
; WHAT IT DOES: Goes to the code a table at $D687 names for the object's state (Stage 0A's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByStateTable101F675Table: a handler's address per OBJ_STATE value
; @disc load scene 66
; @disc rets JumpByStateTable101F675Table 71:D687 4 pick=D2BB:StartWithFrameFromArg101F,D68F:StateOnWhenSlot30Free101F,D698:WakeWhenNear101F,D6AD:SpillThenEnd101F
JumpByStateTable101F675:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByStateTable101F675Table,y
    pha
    sep #$20
.a8
    rts

; @original JumpByStateTable10CB26D 70:B26D
; WHAT IT DOES: Goes to the code a table at $B27F names for the object's state (Secret stage 0A's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByStateTable10CB26DTable: a handler's address per OBJ_STATE value
; @disc load scene 69
; @disc rets JumpByStateTable10CB26DTable 70:B27F 7 pick=B28D:LoadThenStartTwoScripts,B2AB:JumpByPhaseTable10CB2AB,B4B3:HomeOnPointSpawning10CB,B5CF:SwoopOrbWhenWounded10CB,B65E:JumpByPhaseTable10CB65E,B90D:CheckThenJump10CC10D,BCE1:JumpByPhaseTable10CC4E1
JumpByStateTable10CB26D:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByStateTable10CB26DTable,y
    pha
    sep #$20
.a8
    rts

; @original JumpByPhaseTable10CB2AB 70:B2AB
; WHAT IT DOES: Goes to the code a table at $B2BD names for the object's OBJ_SUBSTATE (Secret stage 0A's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByPhaseTable10CB2ABTable: a handler's address per OBJ_SUBSTATE value
; @disc load scene 69
; @disc rets JumpByPhaseTable10CB2ABTable 70:B2BD 7 pick=B2CB:ClearSlot4EUnlessCamera18,B2E0:CountThenSoleScriptAndSound,B304:ListThenSound46_10CB,B3BE:CountScriptsThenStepList,B415:RiseThenPlaceWithSound,B45F:RiseThenCueMusic,B4A9:RiseThenCueMusic_at0
JumpByPhaseTable10CB2AB:
.a8
.i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByPhaseTable10CB2ABTable,y
    pha
    sep #$20
.a8
    rts

; @original JumpByPhaseTable10CB65E 70:B65E
; WHAT IT DOES: Goes to the code a table at $B670 names for the object's OBJ_SUBSTATE (Secret stage 0A's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByPhaseTable10CB65ETable: a handler's address per OBJ_SUBSTATE value
; @disc load scene 69
; @disc rets JumpByPhaseTable10CB65ETable 70:B670 8 pick=B680:StepListB697ThenStopY,B6B6:RiseThenPlaceAndDrop,B702:StepListB728ThenRiseSlowly,B72F:SeedWhileLeader10CB,B7A2:ThrowByFrame10CB,B801:ListThenSubstate3_10CC,B82D:BobWhileList10CC,B8C9:WrapToTop10CC
JumpByPhaseTable10CB65E:
.a8
.i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByPhaseTable10CB65ETable,y
    pha
    sep #$20
.a8
    rts

; @original JumpByPhaseTable10CC4E1 70:BCE1
; WHAT IT DOES: Goes to the code a table at $BCF3 names for the object's OBJ_SUBSTATE (Secret stage 0A's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByPhaseTable10CC4E1Table: a handler's address per OBJ_SUBSTATE value
; @disc load scene 69
; @disc rets JumpByPhaseTable10CC4E1Table 70:BCF3 5 pick=BCFD:SoundHitOffWait10CC,BD12:LandThenStartPair10CC,BD39:RestartWhenAboveSlot12_10CC,BD50:ListSeedFreeSlot10CC,BDBA:DissolveThenBecome29_10CC
JumpByPhaseTable10CC4E1:
.a8
.i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByPhaseTable10CC4E1Table,y
    pha
    sep #$20
.a8
    rts

; @original JumpByStateTable10CD019 71:C019
; WHAT IT DOES: Goes to the code a table at $C02B names for the object's state (Secret stage 0A's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByStateTable10CD019Table: a handler's address per OBJ_STATE value
; @disc load scene 69
; @disc rets JumpByStateTable10CD019Table 71:C02B 5 pick=C035:LoadDelaysAtRandom10CD,C09A:SpiralThenSound10CD,C0C6:StepListC103ThenPickAim,C126:StepListC170ThenMoveAlongAngle,C181:StepListC192ThenClear
JumpByStateTable10CD019:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByStateTable10CD019Table,y
    pha
    sep #$20
.a8
    rts

; @original JumpByStateTable10CD319 71:C319
; WHAT IT DOES: Goes to the code a table at $C32B names for the object's state (Secret stage 0A's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByStateTable10CD319Table: a handler's address per OBJ_STATE value
; @disc load scene 69
; @disc rets JumpByStateTable10CD319Table 71:C32B 3 pick=C331:LoadRecordTail10CD_331,C334:StartFirstObjectWhenCamera2,C358:OpenVerticalShaft10CD
JumpByStateTable10CD319:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByStateTable10CD319Table,y
    pha
    sep #$20
.a8
    rts

; @original JumpByStateTable117B2E6 70:B2E6
; WHAT IT DOES: Goes to the code a table at $B2F8 names for the object's state (Stage 0B's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByStateTable117B2E6Table: a handler's address per OBJ_STATE value
; @disc load scene 72
; @disc rets JumpByStateTable117B2E6Table 70:B2F8 4 pick=40D2:VecLoadObjectRecord,B300:TouchThenTurn117B,B330:PointCallThenCount117B,B34A:ListByWorkEThenState1_117B
JumpByStateTable117B2E6:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByStateTable117B2E6Table,y
    pha
    sep #$20
.a8
    rts

; @original JumpByPhaseTable117B673 70:B673
; WHAT IT DOES: Goes to the code a table at $B685 names for the object's OBJ_SUBSTATE (Stage 0B's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByPhaseTable117B673Table: a handler's address per OBJ_SUBSTATE value
; @disc load scene 72
; @disc rets JumpByPhaseTable117B673Table 70:B685 4 pick=B68D:TurnAround117B,B737:AnimateMoveThenSetUpNextStepB,B761:SwoopAndClimb117B,B80E:FlyTillLevel117C
JumpByPhaseTable117B673:
.a8
.i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByPhaseTable117B673Table,y
    pha
    sep #$20
.a8
    rts

; @original JumpByPhaseTable117C7E2 70:BFE2
; WHAT IT DOES: Goes to the code a table at $BFF4 names for the object's OBJ_SUBSTATE (Stage 0B's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByPhaseTable117C7E2Table: a handler's address per OBJ_SUBSTATE value
; @disc load scene 72
; @disc rets JumpByPhaseTable117C7E2Table 70:BFF4 4 pick=BFFC:LaunchHopByFacing,C020:CountdownNextStepC,C029:LandInFront117D,C041:CountdownStopThenState2
JumpByPhaseTable117C7E2:
.a8
.i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByPhaseTable117C7E2Table,y
    pha
    sep #$20
.a8
    rts

; @original JumpByPhaseTable117D052 71:C052
; WHAT IT DOES: Goes to the code a table at $C064 names for the object's OBJ_SUBSTATE (Stage 0B's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByPhaseTable117D052Table: a handler's address per OBJ_SUBSTATE value
; @disc load scene 72
; @disc rets JumpByPhaseTable117D052Table 71:C064 5 pick=C070:NextRandomMove117D,C097:WalkByList117D,C102:LeapByDistance117D,C13E:ListThenSubstate117D,C15A:ListLandThen117D
JumpByPhaseTable117D052:
.a8
.i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByPhaseTable117D052Table,y
    pha
    sep #$20
.a8
    rts

; @original JumpByStateTable117D4F7 71:C4F7
; WHAT IT DOES: Goes to the code a table at $C509 names for the object's state (Stage 0B's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByStateTable117D4F7Table: a handler's address per OBJ_STATE value
; @disc load scene 72
; @disc rets JumpByStateTable117D4F7Table 71:C509 6 pick=C515:LoadFacingWithPrevious117D,C53D:LandThenStateOn117D,C548:WalkForwardUntilNear117D,C5C6:WalkBackUntilFar117D,C5E3:JumpByPhaseTable117D5E3,C742:ThrowAndRise117D
JumpByStateTable117D4F7:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByStateTable117D4F7Table,y
    pha
    sep #$20
.a8
    rts

; @original JumpByPhaseTable117D5E3 71:C5E3
; WHAT IT DOES: Goes to the code a table at $C5F5 names for the object's OBJ_SUBSTATE (Stage 0B's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByPhaseTable117D5E3Table: a handler's address per OBJ_SUBSTATE value
; @disc load scene 72
; @disc rets JumpByPhaseTable117D5E3Table 71:C5F5 5 pick=C5FF:NextSubstateByHeight117D,C668:PlayC684AndStartKind32_117D,C6B5:PlayC6C8AndStartKind32_117D,C6D3:PlayC6E6AndStartKind32_117D,C6F5:PlayC725MovingAlongX117D
JumpByPhaseTable117D5E3:
.a8
.i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByPhaseTable117D5E3Table,y
    pha
    sep #$20
.a8
    rts

; @original JumpByStateTable117D7EB 71:C7EB
; WHAT IT DOES: Goes to the code a table at $C7FD names for the object's state (Stage 0B's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByStateTable117D7EBTable: a handler's address per OBJ_STATE value
; @disc load scene 72
; @disc rets JumpByStateTable117D7EBTable 71:C7FD 4 pick=C805:LoadLeapByKind117E,C88E:ListFlyThenFall117E,C8CF:AccelerateToSpeed117E,C90F:ListThenMove117E_10F
JumpByStateTable117D7EB:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByStateTable117D7EBTable,y
    pha
    sep #$20
.a8
    rts

; @original JumpByStateTable117E11D 71:C91D
; WHAT IT DOES: Goes to the code a table at $C92F names for the object's state (Stage 0B's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByStateTable117E11DTable: a handler's address per OBJ_STATE value
; @disc load scene 72
; @disc rets JumpByStateTable117E11DTable 71:C92F 4 pick=40D2:VecLoadObjectRecord,C937:NoRoutine72_C937,C989:LeapByNextFacing117E,C99D:FallUnlimited117E
JumpByStateTable117E11D:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByStateTable117E11DTable,y
    pha
    sep #$20
.a8
    rts

; @original JumpByStateTable117F13A 71:D13A
; WHAT IT DOES: Goes to the code a table at $D14C names for the object's state (Stage 0B's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByStateTable117F13ATable: a handler's address per OBJ_STATE value
; @disc load scene 72
; @disc rets JumpByStateTable117F13ATable 71:D14C 3 pick=D152:StartFromRecord117F,D156:WaitOnLeader117F,D180:OrbitingSkull117F
JumpByStateTable117F13A:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByStateTable117F13ATable,y
    pha
    sep #$20
.a8
    rts

; @original JumpByStateTable117F278 71:D278
; WHAT IT DOES: Goes to the code a table at $D28A names for the object's state (Stage 0B's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByStateTable117F278Table: a handler's address per OBJ_STATE value
; @disc load scene 72
; @disc rets JumpByStateTable117F278Table 71:D28A 6 pick=D379:LoadWithArms117F,D3A6:JumpByPhaseTable117F3A6,D43E:TurnToAttack117F,D49F:TurnToBackOff117F,D4BC:JumpByPhaseTable117F4BC,D67C:JumpByPhaseTable117F67C
JumpByStateTable117F278:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByStateTable117F278Table,y
    pha
    sep #$20
.a8
    rts

; @original JumpByPhaseTable117F3A6 71:D3A6
; WHAT IT DOES: Goes to the code a table at $D3B8 names for the object's OBJ_SUBSTATE (Stage 0B's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByPhaseTable117F3A6Table: a handler's address per OBJ_SUBSTATE value
; @disc load scene 72
; @disc rets JumpByPhaseTable117F3A6Table 71:D3B8 3 pick=D3BE:LockScrollAtScreen3_117F,D3D8:HoldThenDrop117F,D416:ListDashThenState117F
JumpByPhaseTable117F3A6:
.a8
.i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByPhaseTable117F3A6Table,y
    pha
    sep #$20
.a8
    rts

; @original JumpByPhaseTable117F4BC 71:D4BC
; WHAT IT DOES: Goes to the code a table at $D4CE names for the object's OBJ_SUBSTATE (Stage 0B's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByPhaseTable117F4BCTable: a handler's address per OBJ_SUBSTATE value
; @disc load scene 72
; @disc rets JumpByPhaseTable117F4BCTable 71:D4CE 6 pick=D4DA:NextOfCycle117F_4DA,D500:ChargeUntilListEnds117F,D553:ListSpeedThenCount117F,D584:ChargeList117F,D600:ListThrow117F,D65D:NextWaitToState3_117F
JumpByPhaseTable117F4BC:
.a8
.i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByPhaseTable117F4BCTable,y
    pha
    sep #$20
.a8
    rts

; @original JumpByPhaseTable117F67C 71:D67C
; WHAT IT DOES: Goes to the code a table at $D68E names for the object's OBJ_SUBSTATE (Stage 0B's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByPhaseTable117F67CTable: a handler's address per OBJ_SUBSTATE value
; @disc load scene 72
; @disc rets JumpByPhaseTable117F67CTable 71:D68E 3 pick=D694:SoundE2AndClearNext117F,D6AB:PlayD6D2ShedKind9E117F,D72F:RaiseSlot67_117F
JumpByPhaseTable117F67C:
.a8
.i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByPhaseTable117F67CTable,y
    pha
    sep #$20
.a8
    rts

; @original JumpByStateTable117F7C7 71:D7C7
; WHAT IT DOES: Goes to the code a table at $D7D9 names for the object's state (Stage 0B's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByStateTable117F7C7Table: a handler's address per OBJ_STATE value
; @disc load scene 72
; @disc rets JumpByStateTable117F7C7Table 71:D7D9 3 pick=40D2:VecLoadObjectRecord,D7DF:LeapByFacing117F,D805:LeapByFacing117F_p26
JumpByStateTable117F7C7:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByStateTable117F7C7Table,y
    pha
    sep #$20
.a8
    rts

; @original JumpByStateTable12D04CD 6B:9CCD
; WHAT IT DOES: Goes to the code a table at $9CDF names for the object's state (Stage 0C's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByStateTable12D04CDTable: a handler's address per OBJ_STATE value
; @disc load scene 75
; @disc rets JumpByStateTable12D04CDTable 6B:9CDF 7 pick=9CED:LoadFrameByArg12D0,9CFC:LoadFrameByArg12D0_pF,9D01:StruckDoor12D0,9D67:NoRoutine75_9D67,9D71:NoRoutine75_9D71,9DAF:NoRoutine75_9DAF,9DD6:NoRoutine75_9DD6
JumpByStateTable12D04CD:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByStateTable12D04CDTable,y
    pha
    sep #$20
.a8
    rts

; @original JumpByStateTable12DA71E 70:AF1E
; WHAT IT DOES: Goes to the code a table at $AF30 names for the object's state (Stage 0C's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByStateTable12DA71ETable: a handler's address per OBJ_STATE value
; @disc load scene 75
; @disc rets JumpByStateTable12DA71ETable 70:AF30 3 pick=AF36:LoadThenDraw5_12DA,AF40:ArenaStartOnScreen3_12DA,AF73:RunThenFall12DA
JumpByStateTable12DA71E:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByStateTable12DA71ETable,y
    pha
    sep #$20
.a8
    rts

; @original JumpByStateTable12DA793 70:AF93
; WHAT IT DOES: Goes to the code a table at $AFA5 names for the object's state (Stage 0C's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByStateTable12DA793Table: a handler's address per OBJ_STATE value
; @disc load scene 75
; @disc rets JumpByStateTable12DA793Table 70:AFA5 6 pick=AFB1:LoadClearFlagWait12DA,AFBC:SoundScriptEvery180_12DA,AFD8:StartSlot16KindByField92_12DA,B051:MarkSaveThenWaitSlot16_12DB,B06D:CountScriptAndChannel12DB,B08D:ClearUnlessScriptFive12DB
JumpByStateTable12DA793:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByStateTable12DA793Table,y
    pha
    sep #$20
.a8
    rts

; @original JumpByStateTable12DB120 70:B120
; WHAT IT DOES: Goes to the code a table at $B132 names for the object's state (Stage 0C's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByStateTable12DB120Table: a handler's address per OBJ_STATE value
; @disc load scene 75
; @disc rets JumpByStateTable12DB120Table 70:B132 5 pick=40D2:VecLoadObjectRecord,B13C:WaitForScreen3_12DB,B16D:HoldThenShoot12DB,B25E:CountThenFire12DB,B2A8:MoveY12DB_2A8
JumpByStateTable12DB120:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByStateTable12DB120Table,y
    pha
    sep #$20
.a8
    rts

; @original JumpByStateTable12DB2AC 70:B2AC
; WHAT IT DOES: Goes to the code a table at $B2BE names for the object's state (Stage 0C's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByStateTable12DB2ACTable: a handler's address per OBJ_STATE value
; @disc load scene 75
; @disc rets JumpByStateTable12DB2ACTable 70:B2BE 4 pick=B2C6:LoadRiseAndScript12DB,B2E6:CountThenSound73_12DB,B2F4:SpiralDown12DB,B33C:ThrowWhileCounting12DB
JumpByStateTable12DB2AC:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByStateTable12DB2ACTable,y
    pha
    sep #$20
.a8
    rts

; @original JumpByPhaseTable12DB533 70:B533
; WHAT IT DOES: Goes to the code a table at $B545 names for the object's OBJ_SUBSTATE (Stage 0C's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByPhaseTable12DB533Table: a handler's address per OBJ_SUBSTATE value
; @disc load scene 75
; @disc rets JumpByPhaseTable12DB533Table 70:B545 10 pick=B559:NextSubstateOrState2_12DB,B578:WaitThenSubstate12DB_578,B581:ListCountSoundSpawn12DB,B5B5:SoundRestartSubstate12DB_5B5,B5C4:ListThenWideBox12DB,B5F4:RiseThenAim12DB,B643:SinkToB0_12DB,B6D1:DripThenAim12DB,B70B:RiseToTop12DB,B746:ListThenBox12DB
JumpByPhaseTable12DB533:
.a8
.i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByPhaseTable12DB533Table,y
    pha
    sep #$20
.a8
    rts

; @original JumpByPhaseTable12DB772 70:B772
; WHAT IT DOES: Goes to the code a table at $B784 names for the object's OBJ_SUBSTATE (Stage 0C's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByPhaseTable12DB772Table: a handler's address per OBJ_SUBSTATE value
; @disc load scene 75
; @disc rets JumpByPhaseTable12DB772Table 70:B784 2 pick=B788:StopAndClearRaster12DB,B7AA:FallBurstsThenKind2A12DB
JumpByPhaseTable12DB772:
.a8
.i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByPhaseTable12DB772Table,y
    pha
    sep #$20
.a8
    rts

; @original JumpByStateTable12DC388 70:BB88
; WHAT IT DOES: Goes to the code a table at $BB9A names for the object's state (Stage 0C's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByStateTable12DC388Table: a handler's address per OBJ_STATE value
; @disc load scene 75
; @disc rets JumpByStateTable12DC388Table 70:BB9A 7 pick=BBA8:LoadWithEightStreamers12DC,BBDC:LandThenHittable12DC,BC13:StalkNear12DC,BCF7:RetreatFar12DC,BD26:JumpByPhaseTable12DC526,BEF6:ChargeCountHits12DC,BF59:TurnThenSubstate12DC
JumpByStateTable12DC388:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByStateTable12DC388Table,y
    pha
    sep #$20
.a8
    rts

; @original JumpByPhaseTable12DC526 70:BD26
; WHAT IT DOES: Goes to the code a table at $BD38 names for the object's OBJ_SUBSTATE (Stage 0C's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByPhaseTable12DC526Table: a handler's address per OBJ_SUBSTATE value
; @disc load scene 75
; @disc rets JumpByPhaseTable12DC526Table 70:BD38 8 pick=BD48:NextSubstateOfEight12DC,BD69:SpitWhileList12DC,BDC8:BobSpawnWhileList12DC,BE2F:ThrowUp12DC,BE48:SpinCount12DC,BE5F:AimThenFallToState2_12DC,BEC2:LaunchUpByFacing12DC,BEE5:BobFallThenState2_12DC
JumpByPhaseTable12DC526:
.a8
.i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByPhaseTable12DC526Table,y
    pha
    sep #$20
.a8
    rts

; @original JumpByStateTable12DD199 71:C199
; WHAT IT DOES: Goes to the code a table at $C1AB names for the object's state (Stage 0C's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByStateTable12DD199Table: a handler's address per OBJ_STATE value
; @disc load scene 75
; @disc rets JumpByStateTable12DD199Table 71:C1AB 3 pick=40D2:VecLoadObjectRecord,C1B1:LaunchAtListEnd12DD,C1FB:ListThenMove12DD_1FB
JumpByStateTable12DD199:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByStateTable12DD199Table,y
    pha
    sep #$20
.a8
    rts

; @original JumpByPhaseTable12DD534 71:C534
; WHAT IT DOES: Goes to the code a table at $C546 names for the object's OBJ_SUBSTATE (Stage 0C's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByPhaseTable12DD534Table: a handler's address per OBJ_SUBSTATE value
; @disc load scene 75
; @disc rets JumpByPhaseTable12DD534Table 71:C546 6 pick=C552:NextOfCycle12DD_552,C578:SubstateOn12DD,C57C:ListSoundAt48_12DD,C5C2:RasterFromLineBF_12DD,C5CE:AnimateToStep3Spawn12DD,C61C:AnimateToStep4Spawn12DD
JumpByPhaseTable12DD534:
.a8
.i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByPhaseTable12DD534Table,y
    pha
    sep #$20
.a8
    rts

; @original JumpByPhaseTable12DE3D2 71:CBD2
; WHAT IT DOES: Goes to the code a table at $CBE4 names for the object's OBJ_SUBSTATE (Stage 0C's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByPhaseTable12DE3D2Table: a handler's address per OBJ_SUBSTATE value
; @disc load scene 75
; @disc rets JumpByPhaseTable12DE3D2Table 71:CBE4 7 pick=CBF2:SoundAndNextOfCycle12DE,CC1A:ChaseTillNear12DE,CC58:StrikeList12DE,CCAC:ListThenLeap12DE,CCD6:ListFallThenCrash12DE,CD1A:DripLevelYThenState3_12DE,CDA6:ListThenShoot13_12DE
JumpByPhaseTable12DE3D2:
.a8
.i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByPhaseTable12DE3D2Table,y
    pha
    sep #$20
.a8
    rts

; @original JumpByPhaseTable12DE5E8 71:CDE8
; WHAT IT DOES: Goes to the code a table at $CDFA names for the object's OBJ_SUBSTATE (Stage 0C's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByPhaseTable12DE5E8Table: a handler's address per OBJ_SUBSTATE value
; @disc load scene 75
; @disc rets JumpByPhaseTable12DE5E8Table 71:CDFA 3 pick=CE00:FallListThenWait12DE,CE2A:DissolveThenWait12DE,CE48:RunThenCountClear12DE
JumpByPhaseTable12DE5E8:
.a8
.i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByPhaseTable12DE5E8Table,y
    pha
    sep #$20
.a8
    rts

; @original JumpByStateTable13FB13D 70:B13D
; WHAT IT DOES: Goes to the code a table at $B14F names for the object's state (Secret stage 0C's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByStateTable13FB13DTable: a handler's address per OBJ_STATE value
; @disc load scene 78
; @disc rets JumpByStateTable13FB13DTable 70:B14F 3 pick=B155:DrawScript5At13FB155,B15F:StartWhenThreeThenDraw13FB,B192:PushThenFall13FB
JumpByStateTable13FB13D:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByStateTable13FB13DTable,y
    pha
    sep #$20
.a8
    rts

; @original JumpByStateTable13FB366 70:B366
; WHAT IT DOES: Goes to the code a table at $B378 names for the object's state (Secret stage 0C's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByStateTable13FB366Table: a handler's address per OBJ_STATE value
; @disc load scene 78
; @disc rets JumpByStateTable13FB366Table 70:B378 6 pick=B384:LoadAboveAndScript13FB,B3A0:JumpByPhaseTable13FB3A0,B4D9:PaceTowardUnlessLeader13FB,B57D:BySubstate13FB,B70F:JumpByPhaseTable13FB70F,B7AF:CheckThenJump13FB7AF
JumpByStateTable13FB366:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByStateTable13FB366Table,y
    pha
    sep #$20
.a8
    rts

; @original JumpByPhaseTable13FB3A0 70:B3A0
; WHAT IT DOES: Goes to the code a table at $B3B2 names for the object's OBJ_SUBSTATE (Secret stage 0C's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByPhaseTable13FB3A0Table: a handler's address per OBJ_SUBSTATE value
; @disc load scene 78
; @disc rets JumpByPhaseTable13FB3A0Table 70:B3B2 5 pick=B3BC:StartKind3DAt17_13FB,B3CA:StartOnScreen3_13FB,B3DA:LimitThenSink13FB,B3FF:LandAtA8_13FB,B420:ListThenWakeWithMusic13FB
JumpByPhaseTable13FB3A0:
.a8
.i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByPhaseTable13FB3A0Table,y
    pha
    sep #$20
.a8
    rts

; @original JumpByPhaseTable13FB70F 70:B70F
; WHAT IT DOES: Goes to the code a table at $B721 names for the object's OBJ_SUBSTATE (Secret stage 0C's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByPhaseTable13FB70FTable: a handler's address per OBJ_SUBSTATE value
; @disc load scene 78
; @disc rets JumpByPhaseTable13FB70FTable 70:B721 2 pick=B725:CycleAndSpawn13FB,B74E:StrikeSoundsByStep13FB
JumpByPhaseTable13FB70F:
.a8
.i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByPhaseTable13FB70FTable,y
    pha
    sep #$20
.a8
    rts

; @original JumpByPhaseTable13FC3DF 70:BBDF
; WHAT IT DOES: Goes to the code a table at $BBF1 names for the object's OBJ_SUBSTATE (Secret stage 0C's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByPhaseTable13FC3DFTable: a handler's address per OBJ_SUBSTATE value
; @disc load scene 78
; @disc rets JumpByPhaseTable13FC3DFTable 70:BBF1 10 pick=BC05:NextSubstateByTable13FC,BC22:ListThenHitTest13FC,BC68:SwoopWhileTimed13FC,BD15:ListThenState213FC_515,BD3A:WaitThenSubstate13FC_53A,BD43:OrbitCountThenRaster13FC,BD86:HomeBesidePlayer13FC,BE63:WaitThenSubstate13FC_663,BE6C:ChaseSlot13_13FC,BF22:OrbitSlot13_13FC
JumpByPhaseTable13FC3DF:
.a8
.i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByPhaseTable13FC3DFTable,y
    pha
    sep #$20
.a8
    rts

; @original JumpByPhaseTable13FC779 70:BF79
; WHAT IT DOES: Goes to the code a table at $BF8B names for the object's OBJ_SUBSTATE (Secret stage 0C's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByPhaseTable13FC779Table: a handler's address per OBJ_SUBSTATE value
; @disc load scene 78
; @disc rets JumpByPhaseTable13FC779Table 70:BF8B 4 pick=BF93:HideThenWait13FC,BFA5:ChaseSlot13Again13FC,C05B:OrbitSlot13X13FD,C0E9:PuffsThenClear13FD
JumpByPhaseTable13FC779:
.a8
.i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByPhaseTable13FC779Table,y
    pha
    sep #$20
.a8
    rts

; @original JumpByPhaseTable13FD1E2 71:C1E2
; WHAT IT DOES: Goes to the code a table at $C1F4 names for the object's OBJ_SUBSTATE (Secret stage 0C's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByPhaseTable13FD1E2Table: a handler's address per OBJ_SUBSTATE value
; @disc load scene 78
; @disc rets JumpByPhaseTable13FD1E2Table 71:C1F4 10 pick=BC05:NextSubstateByTable13FC,BC22:ListThenHitTest13FC,BD15:ListThenState213FC_515,BD3A:WaitThenSubstate13FC_53A,BD43:OrbitCountThenRaster13FC,BD86:HomeBesidePlayer13FC,BE63:WaitThenSubstate13FC_663,BE6C:ChaseSlot13_13FC,BF22:OrbitSlot13_13FC,C208:SwoopWhileTimed13FD
JumpByPhaseTable13FD1E2:
.a8
.i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByPhaseTable13FD1E2Table,y
    pha
    sep #$20
.a8
    rts

; @original JumpByStateTable13FD2B6 71:C2B6
; WHAT IT DOES: Goes to the code a table at $C2C8 names for the object's state (Secret stage 0C's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByStateTable13FD2B6Table: a handler's address per OBJ_STATE value
; @disc load scene 78
; @disc rets JumpByStateTable13FD2B6Table 71:C2C8 6 pick=C2D4:LoadThenStateOrDrop13FD,C2EB:AimWhenBothReady13FD,C30D:SeekingOrb13FD,C37E:MoveUntilBothReady13FD,C3D5:SwingAndCountWord13FD,C420:SwingFallToBC_13FD
JumpByStateTable13FD2B6:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByStateTable13FD2B6Table,y
    pha
    sep #$20
.a8
    rts

; @original JumpByStateTable161B1C6 70:B1C6
; WHAT IT DOES: Goes to the code a table at $B1D8 names for the object's state (Stage 0E's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByStateTable161B1C6Table: a handler's address per OBJ_STATE value
; @disc load scene 81
; @disc rets JumpByStateTable161B1C6Table 70:B1D8 3 pick=B1DE:LoadFlyInByArg161B,B255:BobUntilRandom161B,B2A1:BobAndCount161B
JumpByStateTable161B1C6:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByStateTable161B1C6Table,y
    pha
    sep #$20
.a8
    rts

; @original JumpByPhaseTable161C134 70:B934
; WHAT IT DOES: Goes to the code a table at $B946 names for the object's OBJ_SUBSTATE (Stage 0E's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByPhaseTable161C134Table: a handler's address per OBJ_SUBSTATE value
; @disc load scene 81
; @disc rets JumpByPhaseTable161C134Table 70:B946 3 pick=B94C:AnimateThenLeapAcross161C,B97D:LandThenNextSubstate161C,B988:AnimateThenStateThree161C
JumpByPhaseTable161C134:
.a8
.i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByPhaseTable161C134Table,y
    pha
    sep #$20
.a8
    rts

; @original JumpByPhaseTable161C4B0 70:BCB0
; WHAT IT DOES: Goes to the code a table at $BCC2 names for the object's OBJ_SUBSTATE (Stage 0E's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByPhaseTable161C4B0Table: a handler's address per OBJ_SUBSTATE value
; @disc load scene 81
; @disc rets JumpByPhaseTable161C4B0Table 70:BCC2 3 pick=BCC8:AlternateSubstate1Or2_161C,BCDB:SoundAtStep9ThenState4_161C,BD5B:SpitNumbered161C
JumpByPhaseTable161C4B0:
.a8
.i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByPhaseTable161C4B0Table,y
    pha
    sep #$20
.a8
    rts

; @original JumpByPhaseTable161D1DB 71:C1DB
; WHAT IT DOES: Goes to the code a table at $C1ED names for the object's OBJ_SUBSTATE (Stage 0E's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByPhaseTable161D1DBTable: a handler's address per OBJ_SUBSTATE value
; @disc load scene 81
; @disc rets JumpByPhaseTable161D1DBTable 71:C1ED 7 pick=C1FB:ClearHoldSetRise161D,C211:ListThenAim161D,C243:MoveWhileAbovePlayer161D,C292:HeadForPointThenState2_161D,C2A3:ListThenThreeShots161D,C2D5:RiseFacingByArg161D,C30A:LaunchPlayerAtStep3_161D
JumpByPhaseTable161D1DB:
.a8
.i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByPhaseTable161D1DBTable,y
    pha
    sep #$20
.a8
    rts

; @original JumpByPhaseTable161D366 71:C366
; WHAT IT DOES: Goes to the code a table at $C378 names for the object's OBJ_SUBSTATE (Stage 0E's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByPhaseTable161D366Table: a handler's address per OBJ_SUBSTATE value
; @disc load scene 81
; @disc rets JumpByPhaseTable161D366Table 71:C378 3 pick=C37E:AimAheadOfOwner161D,C3D2:MoveAndCount161D,C3E3:CountDown161D_3E3
JumpByPhaseTable161D366:
.a8
.i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByPhaseTable161D366Table,y
    pha
    sep #$20
.a8
    rts

; @original JumpByPhaseTable161D6E7 71:C6E7
; WHAT IT DOES: Goes to the code a table at $C6F9 names for the object's OBJ_SUBSTATE (Stage 0E's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByPhaseTable161D6E7Table: a handler's address per OBJ_SUBSTATE value
; @disc load scene 81
; @disc rets JumpByPhaseTable161D6E7Table 71:C6F9 4 pick=C701:SubstateByCount161D,C71F:ListLunge161D,C78D:SpeedByFacing161D,C7AA:SlideWhileList161D
JumpByPhaseTable161D6E7:
.a8
.i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByPhaseTable161D6E7Table,y
    pha
    sep #$20
.a8
    rts

; @original JumpByStateTable161E257 71:CA57
; WHAT IT DOES: Goes to the code a table at $CA69 names for the object's state (Stage 0E's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByStateTable161E257Table: a handler's address per OBJ_STATE value
; @disc load scene 81
; @disc rets JumpByStateTable161E257Table 71:CA69 7 pick=CA77:CountDownSpawning161E,CAAF:SinkSpawningKindA2_161E,CB3B:LoadColumnOfFour161E,CB8C:WaitPlayerNearThenCount161E,CBA6:CountDownThenSpreadStates161E,CBD9:RecordThenClear161E,CBE8:SinkAsSlopedBlock161E
JumpByStateTable161E257:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByStateTable161E257Table,y
    pha
    sep #$20
.a8
    rts

; @original JumpByStateTable161F3E3 71:D3E3
; WHAT IT DOES: Goes to the code a table at $D3F5 names for the object's state (Stage 0E's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByStateTable161F3E3Table: a handler's address per OBJ_STATE value
; @disc load scene 81
; @disc rets JumpByStateTable161F3E3Table 71:D3F5 7 pick=D409:StartRingByArg161F,D4D7:FollowChainLink161F
JumpByStateTable161F3E3:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByStateTable161F3E3Table,y
    pha
    sep #$20
.a8
    rts

; @original JumpByStateTable161F5C0 71:D5C0
; WHAT IT DOES: Goes to the code a table at $D5D2 names for the object's state (Stage 0E's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByStateTable161F5C0Table: a handler's address per OBJ_STATE value
; @disc load scene 81
; @disc rets JumpByStateTable161F5C0Table 71:D5D2 5 pick=40D2:VecLoadObjectRecord,D5DE:BreakableDoor161F,D627:NoRoutine81_D627,D631:NoRoutine81_D631,D650:SetField8CFromArg161F
JumpByStateTable161F5C0:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByStateTable161F5C0Table,y
    pha
    sep #$20
.a8
    rts

; @original JumpByPhaseTable16CB226 70:B226
; WHAT IT DOES: Goes to the code a table at $B238 names for the object's OBJ_SUBSTATE (Secret stage 0E's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByPhaseTable16CB226Table: a handler's address per OBJ_SUBSTATE value
; @disc load scene 84
; @disc rets JumpByPhaseTable16CB226Table 70:B238 10 pick=B24C:ClearSlotsWhenScrollZero,B267:WaitThenScriptSound16CB,B27E:StepListB2A7ThenPlace,B2D4:CountThenRiseWithFlash,B2F6:StepListB36AThenCount,B315:SwingBack16CB,B373:SwingForth16CB,B3C8:CountThenJumpRight,B3EE:StepListB404ThenTimer,B40B:HomeWithCues16CB
JumpByPhaseTable16CB226:
.a8
.i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByPhaseTable16CB226Table,y
    pha
    sep #$20
.a8
    rts

; @original JumpByPhaseTable16CB539 70:B539
; WHAT IT DOES: Goes to the code a table at $B54B names for the object's OBJ_SUBSTATE (Secret stage 0E's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByPhaseTable16CB539Table: a handler's address per OBJ_SUBSTATE value
; @disc load scene 84
; @disc rets JumpByPhaseTable16CB539Table 70:B54B 2 pick=B54F:StartKindFromTableAtSlot16,B56F:HomeSpawningThenRest16CB
JumpByPhaseTable16CB539:
.a8
.i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByPhaseTable16CB539Table,y
    pha
    sep #$20
.a8
    rts

; @original JumpByStateTable16CB76A 70:B76A
; WHAT IT DOES: Goes to the code a table at $B77C names for the object's state (Secret stage 0E's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByStateTable16CB76ATable: a handler's address per OBJ_STATE value
; @disc load scene 84
; @disc rets JumpByStateTable16CB76ATable 70:B77C 3 pick=B782:LoadThenPlaceAtLeft,B7A3:ThenLaunch16CB,B7C3:FallThenGone16CB
JumpByStateTable16CB76A:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByStateTable16CB76ATable,y
    pha
    sep #$20
.a8
    rts

; @original JumpByStateTable16CC06E 70:B86E
; WHAT IT DOES: Goes to the code a table at $B880 names for the object's state (Secret stage 0E's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByStateTable16CC06ETable: a handler's address per OBJ_STATE value
; @disc load scene 84
; @disc rets JumpByStateTable16CC06ETable 70:B880 3 pick=B886:LoadWithLimbs16CC,B8CA:RiseListSlowing16CC,B965:CheckThenJump16CC165
JumpByStateTable16CC06E:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByStateTable16CC06ETable,y
    pha
    sep #$20
.a8
    rts

; @original JumpByStateTable16CC36D 70:BB6D
; WHAT IT DOES: Goes to the code a table at $BB7F names for the object's state (Secret stage 0E's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByStateTable16CC36DTable: a handler's address per OBJ_STATE value
; @disc load scene 84
; @disc rets JumpByStateTable16CC36DTable 70:BB7F 3 pick=BB85:LoadTossFromSlot17_16CC,BBA9:ListSinkToB8Then16CC,BBE0:ListThenClearOnCount16CC
JumpByStateTable16CC36D:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByStateTable16CC36DTable,y
    pha
    sep #$20
.a8
    rts

; @original JumpByStateTable16CC3F4 70:BBF4
; WHAT IT DOES: Goes to the code a table at $BC06 names for the object's state (Secret stage 0E's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByStateTable16CC3F4Table: a handler's address per OBJ_STATE value
; @disc load scene 84
; @disc rets JumpByStateTable16CC3F4Table 70:BC06 3 pick=BC0C:LoadThenRandomPlace,BC36:StepListBC5CThenAimAtPlayer,BC6B:ListSpiralOut16CC
JumpByStateTable16CC3F4:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByStateTable16CC3F4Table,y
    pha
    sep #$20
.a8
    rts

; @original JumpByStateTable18DB1AE 70:B1AE
; WHAT IT DOES: Goes to the code a table at $B1C0 names for the object's state (Stage 10's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByStateTable18DB1AETable: a handler's address per OBJ_STATE value
; @disc load scene 87
; @disc rets JumpByStateTable18DB1AETable 70:B1C0 9 pick=B1D2:LoadSpawnScript18DB,B1E9:JumpByPhaseTable18DB1E9,B296:FaceThenSubstate18DB,B463:JumpByPhaseTable18DB463,B5AF:JumpByPhaseTable18DB5AF,B6AA:ChecksListThenNextState18DB,B735:HopThenFall18DB,B811:CheckedJump18DC011,B9A1:JumpByPhaseTable18DC1A1
JumpByStateTable18DB1AE:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByStateTable18DB1AETable,y
    pha
    sep #$20
.a8
    rts

; @original JumpByPhaseTable18DB1E9 70:B1E9
; WHAT IT DOES: Goes to the code a table at $B1FB names for the object's OBJ_SUBSTATE (Stage 10's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByPhaseTable18DB1E9Table: a handler's address per OBJ_SUBSTATE value
; @disc load scene 87
; @disc rets JumpByPhaseTable18DB1E9Table 70:B1FB 4 pick=B203:StartAtLevelX100_18DB,B21D:CountDown18DB_21D,B22A:ListThenSpawn26_18DB,B260:StopMusicOnStep18DB
JumpByPhaseTable18DB1E9:
.a8
.i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByPhaseTable18DB1E9Table,y
    pha
    sep #$20
.a8
    rts

; @original JumpByPhaseTable18DB463 70:B463
; WHAT IT DOES: Goes to the code a table at $B475 names for the object's OBJ_SUBSTATE (Stage 10's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByPhaseTable18DB463Table: a handler's address per OBJ_SUBSTATE value
; @disc load scene 87
; @disc rets JumpByPhaseTable18DB463Table 70:B475 7 pick=B483:LaunchByFacing18DB,B4AF:MoveThenStartFour18DB,B4CA:ListThenWait18DB,B4F1:AccelerateUp18DB,B510:DiveThenSound18DB,B53C:SwingThenScript18DB,B575:SwingThenChannel18DB
JumpByPhaseTable18DB463:
.a8
.i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByPhaseTable18DB463Table,y
    pha
    sep #$20
.a8
    rts

; @original JumpByPhaseTable18DB5AF 70:B5AF
; WHAT IT DOES: Goes to the code a table at $B5C1 names for the object's OBJ_SUBSTATE (Stage 10's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByPhaseTable18DB5AFTable: a handler's address per OBJ_SUBSTATE value
; @disc load scene 87
; @disc rets JumpByPhaseTable18DB5AFTable 70:B5C1 3 pick=B5C7:RaiseArmed18DB,B63F:CountDown18DB_63F,B648:SinkThenTurn18DB
JumpByPhaseTable18DB5AF:
.a8
.i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByPhaseTable18DB5AFTable,y
    pha
    sep #$20
.a8
    rts

; @original JumpByPhaseTable18DC1A1 70:B9A1
; WHAT IT DOES: Goes to the code a table at $B9B3 names for the object's OBJ_SUBSTATE (Stage 10's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByPhaseTable18DC1A1Table: a handler's address per OBJ_SUBSTATE value
; @disc load scene 87
; @disc rets JumpByPhaseTable18DC1A1Table 70:B9B3 5 pick=B9BF:SoundAndClearThree18DC,B9DE:ListThenTwoScripts18DC,BA0B:CountThenHold18DC,BA1C:CountThenOutburst18DC,BA49:ListSoundThenSpawn30_18DC
JumpByPhaseTable18DC1A1:
.a8
.i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByPhaseTable18DC1A1Table,y
    pha
    sep #$20
.a8
    rts

; @original JumpByStateTable18DD134 71:C134
; WHAT IT DOES: Goes to the code a table at $C146 names for the object's state (Stage 10's overlay).
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled value.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; JumpByStateTable18DD134Table: a handler's address per OBJ_STATE value
; @disc load scene 87
; @disc rets JumpByStateTable18DD134Table 71:C146 9 pick=C158:LoadThenClearBuffer18DD,C164:LoadThenClearBuffer18DD_pC,C165:Raster1A_18DD,C16D:RasterBack_18DD,C173:MarkInPool18DD,C1AD:TakeFromPool18DD,C1DF:CountDown18DD_1DF,C1EA:ShadeToGauge18DD
JumpByStateTable18DD134:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByStateTable18DD134Table,y
    pha
    sep #$20
.a8
    rts

; ---- jump-table targets the disassembly has no routine for (item 7 of snes/game/INTEGRATION.txt) ----
; @original NoRoutine24_B6C1 70:B6C1
; WHAT IT DOES: code of the disc a jump table of this file enters, which the disassembly has no routine for (converted from the disc bytes).
; HOW: The instructions as they are, from the entry on.
; Entry: X the object. Exit: as the code leaves them.
NoRoutine24_B6C1:
.a8
.i8
    inc OBJ_SUBSTATE,x
    rts

; @original NoRoutine39_BA56 70:BA56
; WHAT IT DOES: code of the disc a jump table of this file enters, which the disassembly has no routine for (converted from the disc bytes).
; HOW: The instructions as they are, from the entry on.
; Entry: X the object. Exit: as the code leaves them.
NoRoutine39_BA56:
.a8
.i8
    dec OBJ_WORK_D,x
    bne @LBA5E
    inc OBJ_STATE,x
@LBA5E:
    rts

; @original NoRoutine60_B14E 70:B14E
; WHAT IT DOES: code of the disc a jump table of this file enters, which the disassembly has no routine for (converted from the disc bytes).
; HOW: The instructions as they are, from the entry on.
; Entry: X the object. Exit: as the code leaves them.
NoRoutine60_B14E:
.a8
.i8
    inc OBJ_STATE,x
    rts

; @original NoRoutine60_B19D 70:B19D
; WHAT IT DOES: code of the disc a jump table of this file enters, which the disassembly has no routine for (converted from the disc bytes).
; HOW: The instructions as they are, from the entry on.
; Entry: X the object. Exit: as the code leaves them.
NoRoutine60_B19D:
.a8
.i8
    lda <zField85
    cmp #$02
    bne @LB1E9
    inc OBJ_STATE,x
    rts
@LB1E9:
    rts

; @original NoRoutine60_B1A7 70:B1A7
; WHAT IT DOES: code of the disc a jump table of this file enters, which the disassembly has no routine for (converted from the disc bytes).
; HOW: The instructions as they are, from the entry on.
; Entry: X the object. Exit: as the code leaves them.
NoRoutine60_B1A7:
.a8
.i8
    dec OBJ_WORK_D,x
    bne @LB1C5
    inc OBJ_WORK_E,x
    lda OBJ_WORK_E,x
    cmp #$04
    bne @LB1C0
    inc OBJ_STATE,x
    lda <zField8C
    ora #$80
    sta <zField8C
    rts
@LB1C0:
    lda #$04
    sta OBJ_WORK_D,x
@LB1C5:
    rts

; @original NoRoutine72_C937 71:C937
; WHAT IT DOES: code of the disc a jump table of this file enters, which the disassembly has no routine for (converted from the disc bytes).
; HOW: The instructions as they are, from the entry on.
; Entry: X the object. Exit: as the code leaves them.
NoRoutine72_C937:
.a8
.i8
    lda OBJ_SPRITE_ATTR+1,x
    sta OBJ_SPRITE_ATTR,x
    lda OBJ_HEALTH+1,x
    cmp #$08
    bcs @LC95A
    lda OBJ_PACE+1,x
    and #$FC
    sta OBJ_PACE+1,x
    lda OBJ_LOOP_FLAGS,x
    and #$FD
    sta OBJ_LOOP_FLAGS,x
    stz OBJ_SPRITE_ATTR,x
    inc OBJ_STATE,x
@LC95A:
    rts

; @original NoRoutine75_9D67 6B:9D67
; WHAT IT DOES: code of the disc a jump table of this file enters, which the disassembly has no routine for (converted from the disc bytes).
; HOW: The instructions as they are, from the entry on.
; Entry: X the object. Exit: as the code leaves them.
NoRoutine75_9D67:
.a8
.i8
    lda <zField85
    cmp #$02
    bne @L9DD5
    inc OBJ_STATE,x
    rts
@L9DD5:
    rts

; @disc load scene 75
; @disc bytes NoRoutine75_Tab9CFD 6B:9CFD 2
; @disc bytes NoRoutine75_Tab9CFF 6B:9CFF 2
; @original NoRoutine75_9D71 6B:9D71
; WHAT IT DOES: code of the disc a jump table of this file enters, which the disassembly has no routine for (converted from the disc bytes).
; HOW: The instructions as they are, from the entry on.
; Entry: X the object. Exit: as the code leaves them.
NoRoutine75_9D71:
.a8
.i8
    dec OBJ_WORK_D,x
    bne @L9DAE
    inc OBJ_WORK_E,x
    lda OBJ_WORK_E,x
    cmp #$04
    bne @L9D8E
    inc OBJ_STATE,x
    lda <zField8C
    ora #$80
    sta <zField8C
    lda #$71
    JUMP VecSoundCommand
@L9D8E:
    lda #$04
    sta OBJ_WORK_D,x
    lda OBJ_START_ARG,x
    and #$01
    tay
    lda NoRoutine75_Tab9CFD,y
    clc
    adc OBJ_WORK_E,x
    sta OBJ_FRAME,x
    clc
    adc NoRoutine75_Tab9CFF,y
    phx
    ldx #$05
    CALL VecStartListChannelKind2
    plx
@L9DAE:
    rts

; @original NoRoutine75_9DAF 6B:9DAF
; WHAT IT DOES: code of the disc a jump table of this file enters, which the disassembly has no routine for (converted from the disc bytes).
; HOW: The instructions as they are, from the entry on.
; Entry: X the object. Exit: as the code leaves them.
NoRoutine75_9DAF:
.a8
.i8
    lda <zField8C
    bmi @L9DD5
    inc OBJ_STATE,x
    lda #$04
    sta OBJ_WORK_D,x
    lda OBJ_START_ARG,x
    and #$0F
    cmp #$02
    bcc @L9DD0
    cmp #$06
    bcc @L9DD2
    cmp #$0A
    beq @L9DD2
    cmp #$0B
    beq @L9DD2
@L9DD0:
    bra @L9DD5
@L9DD2:
    inc OBJ_STATE,x
@L9DD5:
    rts

; @original NoRoutine75_9DD6 6B:9DD6
; WHAT IT DOES: code of the disc a jump table of this file enters, which the disassembly has no routine for (converted from the disc bytes).
; HOW: The instructions as they are, from the entry on.
; Entry: X the object. Exit: as the code leaves them.
NoRoutine75_9DD6:
.a8
.i8
    dec OBJ_WORK_D,x
    bne @L9E08
    dec OBJ_WORK_E,x
    bpl @L9DE8
    inc OBJ_STATE,x
    lda #$71
    JUMP VecSoundCommand
@L9DE8:
    lda #$04
    sta OBJ_WORK_D,x
    lda OBJ_START_ARG,x
    and #$01
    tay
    lda NoRoutine75_Tab9CFD,y
    clc
    adc OBJ_WORK_E,x
    sta OBJ_FRAME,x
    clc
    adc NoRoutine75_Tab9CFF,y
    phx
    ldx #$05
    CALL VecStartListChannelKind2
    plx
@L9E08:
    rts

; @original NoRoutine81_D627 71:D627
; WHAT IT DOES: code of the disc a jump table of this file enters, which the disassembly has no routine for (converted from the disc bytes).
; HOW: The instructions as they are, from the entry on.
; Entry: X the object. Exit: as the code leaves them.
NoRoutine81_D627:
.a8
.i8
    lda <zField85
    cmp #$02
    bne @LD673
    inc OBJ_STATE,x
    rts
@LD673:
    rts

; @original NoRoutine81_D631 71:D631
; WHAT IT DOES: code of the disc a jump table of this file enters, which the disassembly has no routine for (converted from the disc bytes).
; HOW: The instructions as they are, from the entry on.
; Entry: X the object. Exit: as the code leaves them.
NoRoutine81_D631:
.a8
.i8
    dec OBJ_WORK_D,x
    bne @LD64F
    inc OBJ_WORK_E,x
    lda OBJ_WORK_E,x
    cmp #$04
    bne @LD64A
    inc OBJ_STATE,x
    lda <zField8C
    ora #$80
    sta <zField8C
    rts
@LD64A:
    lda #$04
    sta OBJ_WORK_D,x
@LD64F:
    rts

; A lone RTS (the disc's byte $60) that tables of this file enter: the last byte of the routine before it in the original.
LeapByFacing117F_p26:
LoadFrameByArg12D0_pF:
LoadFrameByStep0EBB_p10:
LoadThenClearBuffer18DD_pC:
RideWaterThrowing09EB_at0:
RiseThenCueMusic_at0:
    rts
