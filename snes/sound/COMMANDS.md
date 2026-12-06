# Sound commands: static call sites (asm/rondo) and the original's measured runs

| command | kind | static call sites (routine, file:line) | measured runs (original) |
|---|---|---|---|
| $01 | effect | ContinueMenu_at5 (continue_screen.s:886); StageSelectToggleCharacter (title_steps.s:190); StageSelectStage (title_steps.s:200); TallyCount12CF_at3 (stage0c_objects_c.s:723); ContinueMenu152D_at2 (stage_b_census.s:3652); TallyCount152D_at1 (stage_b_census.s:4133); +2 more | play_09_1, play_0B_1, room_09_1_03 |
| $02 | effect | LeaveWhenOff088B_at0 (calls_b43.s:60); ListLandThen117D (calls_b8.s:294); PlaySoundTwo (enemies_l6_stage08.s:311); MariaHurtThrown (maria_hurt.s:421); MariaJumpLand_at0 (maria_jump.s:130); MariaLandOnMarked_tail (maria_jump.s:172); +4 more | attract_82, attract_84, attract_86, attract_87, attract_88; +194 |
| $03 | effect | RichterAttackWithAnimation (richter_state.s:1020) | attract_82, attract_83, attract_84, attract_85, attract_86; +162 |
| $04 | effect | MariaAttackSlot_at2 (maria_attack.s:108) | - |
| $05 | effect | RichterKind4LandMarked_at0 (richter_objects.s:2627) | attract_88 |
| $06 | effect | SpawnAtStep101C (calls_b6.s:243); RichterKind2Fly (richter_objects.s:1647); ThrowAtFrameFive07DB (stage04_objects_b.s:727); SlideInThenRideOrFall0D5D_at1 (stage08_calls_c.s:1665); ShootKind37AtStep5_0D5D (stage08_more_c.s:1107); StartKind32AtStep5_117D (stage0b_objects_c.s:887) | attract_82, attract_87, room_08_0_0F, room_08_2_09, room_0A_1_03; +1 |
| $07 | effect | ChargeList117F (calls_b17.s:240); SpitThenRest161B_at3 (calls_b26.s:467); AttackRounds0F6D_at0 (calls_b47.s:358); RichterKind3Count_at1 (richter_objects.s:1946); RichterKind5Throw (richter_objects.s:2082); ThrustForward093F (stage05_objects_d.s:304) | attract_83, attract_85, attract_8A, attract_8E, room_0E_1_02; +4 |
| $08 | effect | RichterKind3Count_at2 (richter_objects.s:1954) | attract_83, attract_85, attract_8A |
| $09 | effect | RichterKind8Frame_at5 (richter_objects.s:3210); RichterKind20Frame_at0 (richter_objects.s:4378) | - |
| $0A | effect | MariaItem8_at2 (maria_objects_items2.s:346) | - |
| $0B | effect | ClearWhenHurtThenWait (enemies_l8_st17.s:281); HealAndClear (enemies_stage09_temp.s:89); CollectScoreItem (object_dispatch.s:389); ChangeKindFromTable (object_dispatch.s:439); SubStepPickupHitCheck05CA6B3 (pickup_b.s:108); SubStepPickupHitCheck072A6E7 (pickup_b.s:491); +12 more | attract_82, attract_83, attract_84, attract_85, attract_86; +77 |
| $0C | effect | - | attract_83, attract_84, attract_85, attract_86, attract_87; +54 |
| $0D | effect | AddFiftyHeartsOnHit0BFB_at0 (stage07_more_c.s:34) | attract_82, attract_83, attract_84, attract_85, attract_86; +24 |
| $0E | effect | BrakeOrThrow0F6C_at0 (calls_b47.s:97); StageHudStep3CD_at8 (stage_c_census.s:2599); StepStageFrame026E_at6 (stage_census.s:374); StepStageFrame031E_at6 (stage_census.s:780); StepStageFrame043E_at6 (stage_census.s:1186); StepStageFrame064E_at6 (stage_census.s:1592); +5 more | - |
| $0F | effect | StepStageFrame_at5 (stage_tick.s:65); StepStageFrameLong_at5 (stage_tick.s:228) | attract_85, attract_86, attract_87, attract_88, attract_8A; +6 |
| $10 | effect | OrbitingSkull117F (calls_b34.s:488); SwingAndSpeedUp0D5C (stage08_calls_c.s:1133); BurstAfterHitsThenBecomeKind101F_at0 (stage0a_objects_c.s:765) | attract_82, attract_83, attract_84, attract_85, attract_86; +38 |
| $11 | effect | SoundRestartSubstate0CAB_759 (calls_b2.s:117); SpitNumbered161C (calls_b31.s:261); SoundAndArmourFrom5_0B4C (calls_b44.s:677); RichterKind2Fly_at0 (richter_objects.s:1662); RichterKind3Out (richter_objects.s:1810); RichterKind3Back_at0 (richter_objects.s:1889); +2 more | play_05_1, play_08_1, room_05_0_00, room_05_0_09, room_05_1_01; +9 |
| $12 | effect | FollowHolder0EBD_at1 (calls_b24.s:115); ShieldPartByLeader117E_at0 (calls_b33.s:116); BreakIntoPiecesAtFifthHit (enemies_l8_st21.s:92); MariaHitEffects_at1 (maria_hurt.s:289); RichterHitEffects_at1 (richter_hurt.s:310); TrailedOrbit07DB_at2 (stage04_objects_a.s:507); +2 more | attract_89, play_0B_1, play_0B_3, room_06_0_00, room_06_0_01; +8 |
| $13 | effect | LoadSoundThenListClear101C (calls_b12.s:139); SpitDebrisEvery8_16CB (calls_b12.s:540); SpawnWithSoundAtRandom0E0C (calls_b4.s:235); RisingPuff051B (stage02_objects_d.s:90); State6SoundWhenHit0BFE (stage07_calls_c.s:2469); MaybeStartKind9C13FD (stage_unreached_c.s:1819) | attract_85, attract_87, attract_8E, play_02_2, play_04_1; +73 |
| $14 | effect | - | play_0B_3, room_04_2_0C, room_04_2_0E, room_04_3_03, room_04_3_06; +3 |
| $15 | effect | ThrowOnCounts117D_at0 (calls_b38.s:444); SpillThenEnd101F (calls_b40.s:335); ThrowWhileCounting12DB_at1 (calls_b40.s:711); MariaKind15Rain_at1 (maria_objects_kind15.s:592); ThrowOnAnimation051B_at0 (stage02_objects_a.s:189); ThrowRemains051B_at0 (stage02_objects_f.s:506); +3 more | play_02_3, play_0C_3, room_02_0_00, room_02_1_03, room_02_1_04; +4 |
| $16 | effect | LoadRecordOrBurstWhenFlagged_at0 (enemies_l8_st25.s:333) | play_04_1, play_04_2, play_05_1, play_05_2, play_07_1; +21 |
| $17 | effect | - | play_08_1, play_08_2, play_08_3, room_08_0_00, room_08_0_0C; +11 |
| $18 | effect | SpawnWithSound0CAC (calls_b2.s:167); ThrowOnCounts0B4C_at0 (calls_b38.s:64); ThrowOnCounts05CB_at0 (calls_b39.s:29); ThrowOnCounts09EB_at0 (calls_b39.s:72); SpawnInTurn101E (calls_b6.s:273); SpawnType2FAtWaveMarks_at0 (enemies_l8_st13.s:795); +5 more | bands_00, room_05_1_0A |
| $19 | effect | DripWhenLow12DB (calls_b11.s:390); ListSoundThenTurnLeap0B4C (calls_b12.s:52); BounceThenOpen117A (calls_b23.s:353); BounceThenOpen161A (calls_b23.s:495); OrbitUntilLanding101E (calls_b31.s:45); DripAbove16CC (calls_b43.s:974); +37 more | attract_82, attract_83, attract_84, attract_85, attract_86; +23 |
| $1A | effect | StrikeList12DE (calls_b17.s:315); ChargeUntilListEnds117F_at0 (calls_b18.s:306); StrikeByFrame117E (calls_b24.s:221); TurnThenTrail101E (calls_b41.s:288); AimTrailThenSteer12DC (calls_b41.s:439); SoundAtStepNine051B (stage02_objects_b.s:32); +2 more | attract_85, play_02_2, room_02_2_02, room_06_0_00, room_06_0_01; +8 |
| $1B | effect | ListThrow117F (calls_b20.s:403); ThrowRepeatedly093F (stage05_objects_d.s:338) | - |
| $1C | effect | LoadRecordWithSound1C (enemies_l8_st13.s:661) | bands_00, film_00 |
| $1D | effect | SpiralThenSound10CD_at1 (calls_b9.s:362) | attract_8A |
| $1E | effect | SeedWhileLeader10CB_at3 (calls_b21.s:289); MariaKind15Swoop_at1 (maria_objects_kind15.s:422) | attract_8A |
| $1F | effect | ListStrikeThenState4_117E (calls_b12.s:209); LungeFromList0E0B (calls_b28.s:97); ListByWorkIStomp117E_at2 (calls_b28.s:174) | attract_88, play_02_2, play_0B_1, play_0B_3, room_02_2_02; +10 |
| $20 | effect | ListSpit0B4C (calls_b19.s:59) | - |
| $21 | effect | ListThenShoot13_12DE (calls_b7.s:646) | - |
| $22 | effect | MoveOnMap_at3 (file_menu.s:3002); SoundEveryFourthFrame (enemies_stage05_temp.s:1322); SoundEveryFourthFrameC (enemies_stage0b_temp.s:841); SoundEveryFourthFrame0EBF (stage_loose_t_c.s:140) | play_04_1, play_04_2, play_0B_1, play_0B_3, play_0B_5; +9 |
| $23 | effect | Sound23ThenDebris0EBF (calls_b.s:45); RiseTrailingDebris072C (calls_b22.s:12); LandOnRowThenDebris117C (calls_b3.s:171); DebrisBelow0EBB (calls_b9.s:97); BurstAtHeightE0 (enemies_stage06_temp.s:1409); DropAndBurst (enemies_stage06_temp.s:1499); +3 more | attract_83, play_02_1, play_05_1, play_05_2, play_09_1; +47 |
| $24 | effect | MariaHitEffects_at2 (maria_hurt.s:295); RichterHitEffects_at2 (richter_hurt.s:316) | - |
| $25 | effect | LoadHopThenWalk0EC0 (calls_b12.s:107); WaitThenScriptSound16CB (calls_b14.s:431); ListThenScatter0E0C (calls_b17.s:49); ListCountSoundSpawn12DB (calls_b7.s:595); SpawnThreeAtStep12DC (calls_b9.s:523); CountdownSoundThenFollowParent (enemies_stage05_temp.s:1337); +7 more | attract_83, attract_8E, play_02_2, play_05_1, play_0B_1; +26 |
| $26 | effect | SpitByStep18DB (calls_b17.s:445); NextSubstateByTable13FC (calls_b4.s:508); SpawnWhenSlot24Gone18DC (calls_b8.s:700); ThrownPieceThenScatterAndLeave_at3 (enemies_l8_st23.s:88); CountdownSoundThenNextState (enemies_stage05_temp.s:1301); StepShootOnCue (enemies_stage09_temp.s:401); +5 more | attract_85, attract_87, attract_89, play_05_1, room_05_0_00; +3 |
| $27 | effect | ShootAtFrameAB_101D (calls_b9.s:300) | play_0A_2, room_0A_1_0B, room_0A_2_02, room_0A_2_09, room_0A_2_0A |
| $29 | effect | OrbitTowardPoint12DB (calls_b41.s:381); SoundEvery32Frames (enemies_l8_st15.s:554) | attract_82, play_0C_3 |
| $2A | effect | SoundThenSubstate16CC_1FB (calls_b.s:292); StepListThenSoundAndSpawn_at0 (enemies_l8_st15.s:621); TallyStockBonus152D_at0 (stage_b_census.s:4203) | attract_82 |
| $2B | effect | BouncingOrb088B (calls_b35.s:11); SoundThenAimRandomLength (enemies_l6_stage08.s:525) | attract_84 |
| $2C | effect | LoadRecordThenWatchThenDropTwice_at5 (enemies_l8_st17.s:450); WaitThenStepListWithSoundAndBounce_at0 (enemies_l8_st19.s:401); SubStepPickupFall05CA7A8 (pickup_b.s:277); SubStepPickupFall072A7D8 (pickup_b.s:658); SubStepPickupFall088D0E4 (pickup_b.s:1041); SubStepPickupFall09EC62D (pickup_b.s:1292); +11 more | attract_86, play_02_1, room_02_1_01, room_02_1_03, room_02_1_04; +6 |
| $2D | effect | AimAtPlayerAcross088B_at0 (calls_b44.s:381) | - |
| $2E | effect | ListThenThreeShots161D_at1 (calls_b12.s:467); SpitWhileList12DC (calls_b28.s:247); MoveOrAimShot088B_at0 (calls_b8.s:53); StartShotsUnlessThere (enemies_stage0c_temp.s:483) | attract_84, attract_87 |
| $30 | effect | LandWithBurst088B (calls_b44.s:418); MariaItem4Air_at3 (maria_item4.s:332) | - |
| $31 | effect | RichterInvincibleTick_at1 (richter_state.s:1961); MariaInvincibleTick_at1 (richter_state.s:2341) | - |
| $32 | effect | RichterInvincibleTick_at2 (richter_state.s:1966); MariaInvincibleTick_at2 (richter_state.s:2346); TallyStart152D (stage_b_census.s:3745) | - |
| $33 | effect | RichterKind14Frame_at1 (richter_objects.s:3555) | - |
| $34 | effect | MariaCrash0Hover_at1 (maria_objects_crash0.s:152) | - |
| $36 | effect | ContinueStart152D (stage_b_census.s:3318) | - |
| $37 | effect | MariaKind22_at0 (maria_objects_kind15.s:250) | - |
| $3A | effect | BellStruck0EBB_at0 (calls_b30.s:73); StartBreakingByArgument07DF (stage04_objects_h.s:274); FrameAndWaitByArg0A9B (stage06_calls_c.s:577); TurnOnFifthHit0A9C_at2 (stage06_calls_c.s:1080); ShoveToEdgeWhenHit0BFB (stage07_calls_c.s:176); FrameAndTimerByArgSound0D2D (stage08_calls_c.s:17); +3 more | room_09_1_08 |
| $3B | effect | NameEntryType_at0 (file_menu.s:630); PlayerRidesBell0EBD_at3 (calls_b25.s:167); WaitForPressThenAnimate_at3 (enemies_l6_misc.s:58); BannerSpelledOut093A_at1 (stage05_objects_a.s:239); ShowMessage0ECC_at4 (stage_loose_s_c.s:795); StageOpeningStart152D_at0 (stage_b_census.s:2693) | bands_00, film_00, play_00_1, play_00_2, play_00_3; +188 |
| $3C | effect | FileMenuEraseStart_at0 (file_menu.s:202) | - |
| $3D | effect | RichterKind11Start_at0 (richter_objects.s:2963); StageBossScrollToDoor152D_at0 (stage_b_census.s:1148) | - |
| $3E | effect | RichterKind11Start_at1 (richter_objects.s:2966); TallyStockBonus3CD_at0 (stage_c_census.s:4290) | - |
| $3F | effect | FileMenuShopStep_at12 (file_menu.s:2571); FileMenuMapStep_at1 (file_menu.s:2821) | play_00_1, play_00_2, play_00_3, play_02_1, play_02_2; +185 |
| $40 | effect | StageHudStep3CD_at3 (stage_c_census.s:2614) | - |
| $41 | effect | FileMenuCharacterPage_at5 (file_menu.s:492); FileMenuShopStep_at10 (file_menu.s:2583) | - |
| $42 | effect | StepListThenBurstAtFrame18 (enemies_l8_st12.s:664) | bands_00, film_00, play_00_1, play_00_2, play_00_3; +188 |
| $43 | effect | SoundWhenHurtInStatesOneToThree_at1 (enemies_l8_st13.s:272); SoundWhenHurtInStatesOneToThree_at2 (enemies_l8_st13.s:279); StepListThenSound43AtZero (enemies_l8_st13.s:351) | bands_00, film_00, play_00_1, play_00_2, play_00_3; +188 |
| $44 | effect | SoundRestartSubstate10CC_455 (calls_b2.s:344) | - |
| $45 | effect | FallCountThenShoot10CC (calls_b10.s:307) | - |
| $46 | effect | FireTwiceAtStep13_13FB (calls_b12.s:394); FireTwiceAtStep13_13FB_at1 (calls_b12.s:403); ListThenSound46_10CB (calls_b15.s:292); SeekingOrb13FD_at0 (calls_b26.s:413); ArmedPace10CC_at0 (calls_b30.s:163); WalkByList117D (calls_b40.s:549); +5 more | attract_88, attract_8A, play_05_1, play_05_2, room_05_0_00; +2 |
| $47 | effect | SoundScriptEvery180_12DA (calls_b5.s:498) | play_0C_3 |
| $48 | effect | SpawnOnTimerInTable_at1 (enemies_l6_misc.s:356); TallyExtraLife031F_at0 (stage_c_census.s:6238) | attract_88 |
| $49 | effect | HomeBesidePlayer13FC_at0 (calls_b48.s:340) | - |
| $4A | effect | ListFallThenCrash12DE_at0 (calls_b19.s:579); ListLandSounds0E0B (calls_b7.s:148); FallThenSoundAtGround (enemies_l8_st19.s:209); StepListFallThenSoundAtGround (enemies_l8_st19.s:342); MariaHurtKnocked_to2 (maria_hurt.s:515); MariaItem4Air_at6 (maria_item4.s:336); +14 more | attract_86, attract_88, play_0B_3, room_04_2_01, room_04_2_0D; +5 |
| $4B | effect | LoadSoundByArg18DC (calls_b39.s:857) | - |
| $4C | effect | ListThenLaunch27_18DC (calls_b11.s:590) | - |
| $4D | effect | LoadSpeedByFacingAndSlot18DC (calls_b6.s:884); StartByAnimationStep18DB_at0 (calls_b7.s:880) | - |
| $4E | effect | CountOutWhenFlagged07DA (stage04_objects_a.s:427); SparksAtCounts07DD_at1 (stage04_objects_c.s:432); SoundWhenSlot29Low0A9B (stage06_calls_c.s:372); FallThenClearLow0BFB (stage07_calls_c.s:326); LevelWordByStep0D6C (stage08_calls_c.s:3883); BurstAfterHitsThenBecomeKind101F_at0 (stage0a_objects_c.s:799); +1 more | bands_00, film_00, play_00_3, room_04_3_02, room_04_3_03; +2 |
| $4F | effect | TimedCry13FD_at1 (calls_b45.s:846); FallingSpikeTrap07E0_at3 (stage04_objects_h.s:453); CountToSound12DF (stage0c_objects_c.s:1511); StageStartMusic026D (stage_programs_census.s:7217) | play_04_1, play_04_2, play_0C_1, play_0C_3, room_04_0_00; +7 |
| $50 | effect | StageFlashStart_at0 (stage_pickups.s:73); StageClearedWalkOn026D_at4 (stage_programs_census.s:7330) | - |
| $51 | effect | SubStepPickupRest05CA7C3 (pickup_b.s:299); SubStepPickupRest072A7F3 (pickup_b.s:680); SubStepPickupRest088D0FF (pickup_b.s:1063); SubStepPickupRest09EC648 (pickup_b.s:1314); SubStepPickupRest0B4B24E (pickup_b.s:1705); SubStepPickupRest0CAB00F (pickup_b.s:2088); +6 more | - |
| $52 | effect | StockUpWithSound12CF_at0 (calls_b37.s:298); StagePickupExtraLife (stage_pickups.s:251); TallyStart031F (stage_c_census.s:5838); GiveExtraLife (stock_display.s:11) | - |
| $54 | effect | StateSixteenWhenHit088A (calls_b16.s:17); BouncingOrb088B_at0 (calls_b35.s:38); LeaveWhenOff088B_at0 (calls_b43.s:58); FallWithRow6_088B (calls_b44.s:299); ToState11WhenHit088A (calls_b6.s:61); StepStageFrame_at6 (stage_tick.s:80); +1 more | attract_84, attract_85, attract_86, attract_87, attract_88; +7 |
| $55 | music | TitleLogoStart (title.s:80) | attract, attract_82, attract_83, attract_84, attract_85; +199 |
| $56 | music | CountDownThenDrawAndSpawnRing (enemies_l8_st24.s:175); StopSoundWhenTimeRuns07DA (stage04_objects_a.s:99); GateOpen3CD (stage_c_census.s:5607); GateClose3CD (stage_c_census.s:5684) | attract_86, room_04_2_01, room_04_2_0D, room_04_2_0E |
| $57 | music | GateOnScreen4_101D (calls_b29.s:167); OpenAndStartList0BFB (stage07_more_c.s:204) | room_0A_1_03 |
| $58 | music | PlaySound58A (enemies_l8_st26.s:9); PlaySound58B (enemies_l8_st26.s:262); StageBossScrollToDoor3CD_at0 (stage_c_census.s:1509) | play_0A_1, play_0A_2, play_0B_1, play_0B_2, play_0B_3; +30 |
| $59 | music | SprinkleKind9A0EBC (calls_b19.s:119) | play_09_1, room_09_1_01, room_09_1_03, room_09_1_04, room_09_1_08 |
| $5A | music | - | attract_82, attract_83, attract_84, attract_85, attract_86; +15 |
| $5B | music | NextSectionByRoute10BD_at4 (calls_b49.s:480); StageSectionHandover12CD_at4 (stage0c_objects_c.s:169); StageClearedNextRoom_at3 (stage_flow_c.s:188) | play_0C_3, room_0C_0_00, room_10_0_00, room_10_0_01, room_10_0_03; +4 |
| $5C | music | SubStepPickupStart05CA6D3 (pickup_b.s:152); SubStepPickupStart072A707 (pickup_b.s:533); SubStepPickupStart088D00E (pickup_b.s:916); SubStepPickupStart09EC554 (pickup_b.s:1164); SubStepPickupStart0B4B15E (pickup_b.s:1558); SubStepPickupStart0CAA71F (pickup_b.s:1941); +6 more | - |
| $5D | music | TallyStart12CF (stage0c_objects_c.s:357) | - |
| $5E | music | TallyStartStage10_12CF (stage0c_objects_c.s:380) | - |
| $5F | music | MariaKind19Aim_at0 (maria_objects_kind19.s:167); RichterKind6Start (richter_objects.s:2227); RichterKind16Start (richter_objects.s:3759) | - |
| $60 | music | MariaDeathSound (maria_frame.s:265); RichterDeathSound (richter_state.s:443) | attract_82, attract_84, attract_86, attract_87, attract_89; +191 |
| $61 | music | ContinueBegin (continue_screen.s:37) | play_00_1, play_00_2, play_00_3, play_02_1, play_02_2; +185 |
| $62 | voice | RichterHitSoundAndEffects (richter_hurt.s:270) | attract_86, attract_87, bands_00, film_00, play_00_1; +190 |
| $63 | voice | RichterHurtKindThree_at2 (richter_hurt.s:362) | attract_86, attract_8E, play_02_2, room_02_2_02, room_04_2_01; +12 |
| $64 | voice | RichterOutOfHealth_at0 (richter_state.s:572) | attract_82, attract_84, attract_86, attract_87, attract_89; +191 |
| $65 | voice | RichterToHurtAir (richter_state.s:1236); RichterItemCrashFive (richter_state.s:1281) | attract_8E |
| $66 | voice | MariaHitSoundAndEffects (maria_hurt.s:254); StageGateRise026F (stage_programs_census.s:8456); StageGateFall026F (stage_programs_census.s:8490); StageGateRise0320 (stage_programs_census.s:8626); StageGateFall0320 (stage_programs_census.s:8660) | - |
| $67 | voice | MariaHurtKindThree_at2 (maria_hurt.s:349); MariaHurtKindFour_at0 (maria_hurt.s:387) | - |
| $68 | voice | MariaOutOfHealth_at1 (maria_state.s:262) | - |
| $69 | voice | MariaThrowItem (maria_attack.s:177) | - |
| $6A | voice | MariaSequenceMoveStart (maria_attack.s:63) | - |
| $71 | voice | StepFlashTimer (player_states.s:114); StepFlashTimerDown (player_states.s:181); StageGateRise (stage_pickups.s:182); StageGateFall (stage_pickups.s:215) | attract_83, attract_84, attract_85, attract_86, attract_88; +5 |
| $72 | voice | CountThenFire12DB (calls_b19.s:403); SwingBack16CB (calls_b24.s:415); SwingForth16CB (calls_b24.s:462); LandAtA8_13FB (calls_b6.s:598); StateMachineWithSoundAndList_at4 (enemies_l8_st12.s:242) | attract_8E, bands_00, film_00, play_00_1, play_00_2; +189 |
| $73 | voice | CountThenSound73_12DB (calls_b2.s:474); HomeOnPointThenRingAndSound (enemies_l8_st12.s:725); StageDropFly (stage_pickups.s:354) | bands_00, film_00, play_0C_3, stage_00 |
| $74 | voice | StepListMarksThenSound74AtC8 (enemies_l8_st24.s:52); StartSlot16KindByField92_12DA_at2 (stage0c_objects_c.s:1024) | bands_00, film_00, play_00_1, play_00_2, play_00_3; +188 |
| $75 | voice | SoundRestartSubstate12DB_5B5 (calls_b2.s:501); HitSoundThenSpawnPieces (enemies_l8_st12.s:426) | play_0C_3 |
| $76 | voice | StepListThenSoundAndStartChannel86 (enemies_l8_st13.s:173) | film_00 |
| $77 | voice | CountDownWithSound77 (enemies_l8_st12.s:533) | bands_00, film_00, play_00_1, play_00_2, play_00_3; +188 |
| $78 | voice | AnimateCharacterPortrait_tBC59 (file_menu.s:1890); ParryWhenHit12DC_at1 (calls_b9.s:501) | - |
| $79 | voice | AnimateCharacterPortrait_at2 (file_menu.s:1902); ListSoundAt48_12DD (calls_b7.s:623) | - |
| $7A | voice | AttractStartCheck (title_steps.s:293) | bands_00, film_00, play_00_1, play_00_2, play_00_3; +188 |
| $7B | voice | WaitForSlot18ThenList12DD (calls_b11.s:416) | attract_82, attract_83, attract_84, attract_85, attract_86; +198 |
| $7C | voice | SoundAndNextOfCycle12DE (calls_b6.s:548) | play_02_3, room_02_0_00, room_02_1_03, room_02_1_04, stage_02 |
| $7D | voice | ListFallThenCrash12DE_at0 (calls_b19.s:581) | - |
| $7F | voice | BreakPieceByHits051B_at0 (stage02_objects_e.s:301) | room_02_1_07 |
| $81 | voice | BreakWhenCameraReaches051B (stage02_objects_a.s:265); BreakAndLeapWhenCameraReaches051B (stage02_objects_c.s:594) | room_02_1_06 |
| $82 | voice | LoadThenStepListBreakAtFive_at0 (enemies_l6_stage04.s:72); StageBossScrollToDoor026D_at0 (stage_programs_census.s:7040) | - |
| $83 | voice | KillHeadWhenBodyHit051B (stage02_objects_g.s:348) | - |
| $84 | voice | CountDownThenSound84AndAppear (enemies_l8_st15.s:177) | attract_82 |
| $85 | voice | BreakableDoor161F_at1 (calls_b22.s:696); StepListThenLeapWithSound (enemies_l8_st15.s:489); HitCountdownThenTileRows161E_at3 (stage0e_objects_c.s:1343) | attract_82, room_0E_1_02, room_0E_1_04, room_0E_1_05, room_0E_1_0F |
| $86 | voice | StepListThenBurstAtFrame14 (enemies_l8_st15.s:656); SinkAsSlopedBlock161E (stage0e_objects_c.s:1153) | attract_82 |
| $87 | voice | SoundThenSubstate05CB_6F2 (calls_b.s:9); ListLunge161D (calls_b21.s:683) | room_0E_2_0E |
| $88 | voice | ListThenBurstSix161E (calls_b12.s:492); StartPieceStreamA (enemies_stage06_temp.s:897) | attract_83 |
| $89 | voice | SpitThenRest161B_at1 (calls_b26.s:441); StartPieceStreamB (enemies_stage06_temp.s:1017) | attract_83, room_0E_1_02, room_0E_1_04, room_0E_1_05, room_0E_1_0F |
| $8A | voice | RaiseColumn072C (calls_b25.s:11) | - |
| $8B | voice | BurstWhenFlaggedHitB (enemies_stage0b_temp.s:782); AnimateMoveThenSetUpNextStepB (enemies_stage0b_temp.s:1006) | play_04_1, play_04_2, play_0B_3, play_0B_5, room_04_0_00; +6 |
| $8C | voice | StageClearedScrollToEnd_at0 (stage_flow_c.s:277) | - |
| $8D | voice | ShudderWhenHit16CB_at0 (calls_b13.s:277); BossPartsWhenHit07DD_at2 (stage04_objects_c.s:293) | attract_8E, room_04_3_02, room_04_3_03, room_04_3_05 |
| $8E | voice | FallThenGone16CB (calls_b19.s:748); WalkUntilNearSlot4D07DD (stage04_objects_d.s:409) | attract_8E, play_04_1, play_04_2, room_04_1_0B, room_04_2_01; +3 |
| $8F | voice | RiseListSlowing16CC (calls_b17.s:425) | room_04_2_0C, room_04_2_0D, room_04_2_0E, room_04_3_03, room_04_3_06 |
| $90 | voice | ListSoundThenSpawn30_18DC (calls_b8.s:733); ExitDoorWhenHit07E0_at0 (stage04_objects_h.s:590) | - |
| $91 | voice | CountThenSound91_18DB (calls_b4.s:639); ListThenSpawn26_18DB (calls_b7.s:849); CrumbleColumnByTile093A_at1 (stage05_objects_a.s:479); ThrowWhenStruck093A (stage05_objects_a.s:714) | room_05_0_00, stage_05 |
| $92 | voice | SoundAndClearThree18DC (calls_b6.s:850) | room_05_1_0A |
| $93 | voice | DiveThenSound18DB (calls_b9.s:700); AnimateMoveThenSetUpAtRandom (enemies_stage05_temp.s:1413); BurstWhenHit093C (stage05_objects_b.s:198) | room_05_0_00, stage_05 |
| $94 | voice | - | play_05_1, room_05_0_00, room_05_1_01, stage_05 |
| $95 | voice | SlashForward093F_at0 (stage05_objects_d.s:240); ThrustForward093F (stage05_objects_d.s:302) | - |
| $96 | voice | ThrowRepeatedly093F (stage05_objects_d.s:340) | - |
| $97 | voice | RoarThenWait093F (stage05_objects_d.s:405) | - |
| $98 | voice | FishLeapOut0940 (stage05_objects_e.s:571) | - |
| $99 | voice | IntroList088A (calls_b29.s:41) | attract_84 |
| $9A | voice | FallThenSoundAtPeak (enemies_l6_stage08.s:401) | attract_84 |
| $9B | voice | HopAtPlayer088B_at0 (calls_b44.s:443) | attract_84 |
| $9C | voice | LandAtB5_088B_at0 (calls_b7.s:18) | - |
| $9D | voice | - | attract_85 |
| $9E | voice | - | attract_85 |
| $9F | voice | SwitchStateOnHitRow (enemies_stage09_temp.s:164) | attract_85 |
| $A0 | voice | SoundA0AndSink09EB (calls_b5.s:30) | - |
| $A1 | voice | BurstOnLanding (enemies_stage09_temp.s:602); FinalSpinAndEnd (enemies_stage09_temp.s:987) | attract_85 |
| $A2 | voice | CountThenErupt09EB (calls_b9.s:15); WaitForPage2 (enemies_stage09_temp.s:901) | attract_85 |
| $A3 | voice | SinkOnWater09EB_at1 (calls_b26.s:44); CircleOnWater09EB (calls_b34.s:56); SoundAtCount09EB (calls_b5.s:14) | - |
| $A5 | voice | SoundA5ThenSubstateOn0A9F (stage06_calls_c.s:2879); LeapByFacingWithSound0A9F (stage06_calls_c.s:2894) | - |
| $A7 | voice | PlayListSoundThenSpawn0A9C_at0 (stage06_calls_c.s:988) | - |
| $A8 | voice | SpawnDropByField93_0A9F_at1 (stage06_calls_c.s:2338) | - |
| $AA | voice | - | play_06_1, room_06_1_03 |
| $AB | voice | MarkAndSoundAB0A9C (stage06_more_c.s:598) | - |
| $AC | voice | - | play_07_1, room_07_1_01 |
| $AD | voice | - | room_07_0_00, stage_07 |
| $AE | voice | GrabAndSinkPlayer0BFF_at0 (stage07_calls_c.s:3062) | room_07_2_0A |
| $B0 | voice | State4SoundWhenHit0BFD (stage07_calls_c.s:1853); TimedAimSound0BFE (stage07_more_c.s:882) | - |
| $B1 | voice | FrameByAngleUntilHit0BFB (stage07_calls_c.s:759) | - |
| $B2 | voice | DefeatSoundsAndRecord0BFB (stage07_calls_c.s:686) | - |
| $B5 | voice | StepListThenLeapByDistance (enemies_l8_st18.s:89); SoundAndSpawnFiveAtFrame27 (enemies_l8_st18.s:189) | attract_86 |
| $B6 | voice | ChargeThenBrake0B4C_at0 (calls_b20.s:61) | - |
| $B7 | voice | EnterState0FWhenFlagged (enemies_l8_st19.s:73) | - |
| $B8 | voice | SoundThenLeapByFacing (enemies_l8_st18.s:235) | attract_86 |
| $BA | voice | SoundBAAtScreen2 (enemies_l8_st17.s:100) | attract_86 |
| $BB | voice | - | attract_87 |
| $BC | voice | - | attract_87 |
| $BD | voice | - | attract_87 |
| $BE | voice | AimUpUntilTop0CAC (calls_b40.s:117) | - |
| $BF | voice | CountThenCue (enemies_stage0c_temp.s:175) | attract_87 |
| $C0 | voice | LaunchThenFall (enemies_stage0c_temp.s:832) | attract_87 |
| $C1 | voice | SpawnKind9EEvery8Counts0D6C_at0 (stage08_more_c.s:2476) | - |
| $C2 | voice | - | play_08_1, play_08_2, room_08_0_00, room_08_0_0C, room_08_0_0D; +7 |
| $C3 | voice | AimChainAfterWait0D5B (stage08_more_c.s:585) | - |
| $C5 | voice | SinkWhenStoodOn0D5D_at1 (stage08_calls_c.s:1920); SwitchPressedByStanding0D5D_at4 (stage08_calls_c.s:2075) | room_08_0_0F |
| $C6 | voice | LeapByPlayerDistance_at0 (enemies_l8_st20.s:271) | room_09_1_01, room_09_1_03, room_09_1_08, scene_0C, stage_09 |
| $C7 | voice | RunThenNewCourse0EBF (calls_b16.s:191); HitSoundAndSix0EBF (hit_checks_b.s:58) | - |
| $C8 | voice | LiftWhenRoute0EBB_at0 (calls_b32.s:119); SoundWhenRouteTwo0EBB (calls_b36.s:71) | - |
| $C9 | voice | - | room_09_2_02 |
| $CA | voice | - | play_09_2, room_09_2_02 |
| $CB | voice | WeaveThenDive0EBF (calls_b27.s:117) | room_09_1_04 |
| $CC | voice | BellStruck0EBB_at0 (calls_b30.s:87) | - |
| $CD | voice | LungeFromList0E0B (calls_b28.s:95) | attract_88 |
| $CE | voice | ListLandSounds0E0B (calls_b7.s:146) | attract_88 |
| $CF | voice | ListFallCountThen0E0C (calls_b10.s:164); ListChannelThenSlot80_0E0B_at0 (calls_b5.s:126); ListShootAtFrame3B_0E0B (calls_b8.s:102) | attract_88 |
| $D1 | voice | CountDownThenRestartMusicAndScript (enemies_l8_st23.s:29) | attract_89 |
| $D2 | voice | SoundWhenHurtThenFlag (enemies_l8_st21.s:216) | attract_89 |
| $D3 | voice | SoundAndState6WhenFlagged (enemies_l8_st21.s:243) | - |
| $D4 | voice | AttackRounds0F6D_at11 (calls_b47.s:326) | - |
| $D5 | voice | ShedAndBurst0F6D_at2 (calls_b48.s:129) | - |
| $D6 | voice | FlashWhenHurtThenSound (enemies_l8_st25.s:109) | - |
| $D7 | voice | ToState4WhenPlayerClose101D (hit_checks_b.s:283) | - |
| $D9 | voice | - | play_0A_2, room_0A_1_0B |
| $DB | voice | - | room_0A_2_02, room_0A_2_09 |
| $DD | voice | HitSoundToState4_101C (hit_checks_b.s:154) | room_0A_1_03 |
| $DE | voice | HitBringDownSlots101C (hit_checks_b.s:240) | - |
| $DF | voice | - | play_0B_3, play_0B_5, room_0B_0_00, room_0B_5_07, stage_0B |
| $E0 | voice | ChargeList117F (calls_b17.s:238); ChargeUntilListEnds117F_at0 (calls_b18.s:304) | - |
| $E1 | voice | ListThrow117F (calls_b20.s:405) | - |
| $E2 | voice | SoundE2AndClearNext117F (calls_b4.s:368) | - |
| $E3 | voice | WeaveThenDive117C (calls_b34.s:411) | play_0B_1, play_0B_3, play_0B_5, room_0B_0_00, room_0B_1_01; +9 |
| $E4 | voice | CountThenSoleScriptAndSound (enemies_l6_stage10.s:56) | attract_8A |
| $E5 | voice | ThrowByFrame10CB (calls_b21.s:316); BurstRow10CC_at2 (calls_b28.s:136) | - |
| $E6 | voice | SoundHitOffWait10CC (calls_b14.s:352) | - |
| $E7 | voice | RiseThenPlaceWithSound (enemies_l6_stage10.s:134) | attract_8A |
| $E8 | voice | SoundScriptAndPose10CC (calls_b11.s:292) | - |
| $E9 | voice | SwoopOrbWhenWounded10CB (calls_b34.s:237) | attract_8A |
| $FD | balance table | TitleSoundBegin (title_steps.s:138) | bands_00, film_00, play_00_1, play_00_2, play_00_3; +188 |
| $FE | fade | ListThenWakeWithMusic13FB (calls_b13.s:243); StopMusicOnStep18DB_at1 (calls_b18.s:385); SwingBack16CB (calls_b24.s:413); SwingForth16CB (calls_b24.s:460); OpenVerticalShaft10CD_at0 (calls_b31.s:143); NextSectionByRoute10BD_at1 (calls_b49.s:467); +8 more | attract_82, attract_83, attract_84, attract_85, attract_86; +19 |
| $FF | stop all | ContinueMenu_at1 (continue_screen.s:897); RiseThenCueMusic (enemies_l6_stage10.s:178); DefeatSoundsAndRecord0BFB (stage07_calls_c.s:684); StopSound (game_mode.s:704); StageSubModeDeath152D (stage_b_census.s:523); ContinueMenu152D_at0 (stage_b_census.s:3660); +9 more | attract_82, attract_83, attract_84, attract_85, attract_86; +196 |

## Calls whose A is not an immediate (19)

| routine | file:line | the line before |
|---|---|---|
| ScriptSound | attract.s:181 | `lda (zScriptPtr),y` |
| ContinueMenu_at1 | continue_screen.s:895 | `lda a:ContinueVoices,x` |
| StageSelectStep | title_steps.s:167 | `lda a:StageSelectVoices,x` |
| StartAtCountWithSound0CAC_at0 | calls_b11.s:82 | `lda a:StartAtCountWithSound0CACSounds,y` |
| StrikeSoundsByStep13FB | calls_b19.s:610 | `lda a:StrikeSoundsByStep13FBSounds,y` |
| SoundIfOnFirstScreen | camera.s:41 | `pla` |
| PickNextAction_at0 | enemies_stage09_temp.s:352 | `lda a:PickNextActionState+1,y` |
| StepFlyingCue_at0 | enemies_stage09_temp.s:495 | `StepFlyingCue_at0:` |
| StartSoundedPiece | enemies_stage0c_temp.s:923 | `lda a:StartSoundedPieceVxHi+2,y` |
| MariaCrashOnGround_start | maria_attack.s:42 | `beq MariaCrashOnGround_at0` |
| MariaCrash1Enter | maria_objects_crash.s:93 | `lda a:MariaCrash1Sounds,y` |
| CollectHearts | object_dispatch.s:363 | `lda a:CollectHeartsField94s,y` |
| RichterKind18Rise_at0 | richter_objects.s:4112 | `lda a:RichterKind18Sounds,y` |
| SegmentDies051B_at1 | stage02_objects_f.s:427 | `lda a:SegmentDies051BSounds,y` |
| StageFadeTimer152D_at2 | stage_b_census.s:171 | `lda z:zFadeSound` |
| StageFadeTimer3CD_at1 | stage_c_census.s:501 | `lda z:zFadeSound` |
| StageStartSound | stage_flow.s:97 | `sta z:zFadeSound` |
| StageFadeTimer_at1 | stage_flow.s:175 | `lda z:zFadeSound` |
| VecSoundCommand | vectors.s:71 | `VecSoundCommand:` |

Commands in the static list: 191; in the measured runs: 129; in the runs but not static: $0C $14 $17 $5A $94 $9D $9E $AA $AC $AD $BB $BC $BD $C2 $C9 $CA $D9 $DB $DF

## CD tracks: the call and the track in A before it (None: not an immediate)

| call | track | sites |
|---|---|---|
| CdPlayAgain | - | OpenArena0E0B_at0 (calls_b22.s:112); IntroList088A_at1 (calls_b29.s:58); EndHoming16CB (calls_b43.s:925); StartBossWhenStageC0OrLoad_at1 (enemies_l8_st11.s:94); StepListFallThenMusicAgain (enemies_l8_st15.s:275); CountDownThenMusicAgain (enemies_l8_st19.s:141); +43 |
| CdPlayAgain | $02 | StepThenMusicAgain_at0 (enemies_stage06_temp.s:874) |
| CdPlayAgain | $40 | CountDownThenRestartMusicAndScript (enemies_l8_st23.s:21) |
| CdPlayAgain | $FE | StopMusicOnStep18DB_at1 (calls_b18.s:388) |
| CdPlayAgain | $FF | RiseThenCueMusic (enemies_l6_stage10.s:181) |
| CdPlayOnce | - | ScriptPlayTrack (attract.s:264); EndingCommandCdPlay (ending.s:172); MusicSelectStep_tB6F4 (file_menu.s:2162); Scene02CommandCdPlay (scene_02.s:151); Scene0CCommandCdPlay (scene_0c.s:155); Scene0ECommandCdPlay (scene_0e.s:125); +4 |
| CdPlayRepeat | - | VecCdPlayRepeat (vectors.s:599) |
| CdPlayRepeat | $03 | ListThenWakeWithMusic13FB (calls_b13.s:247) |
| CdPlayRepeat | $0E | FileMenuReadSave_at0 (file_menu.s:51); MusicSelectStep_tB6DD (file_menu.s:2148) |
| PlayCdTrack | $C0 | OldCardMain_at1 (old_card.s:104) |

## cd_fade: the type in A (0 full volume, $0C 2.5 s, $08 6 s)

| type | sites |
|---|---|
| - | CdPlayRepeat_at1 (disc_load.s:339); PlayCdTrack_at0 (old_card.s:703); StageFadeTimer152D (stage_b_census.s:168); StageFadeTimer3CD (stage_c_census.s:498); StageFadeTimer (stage_flow.s:172) |
| $0C | FileMenuLeaveStep (file_menu.s:2189); AttractWaitStart (title_steps.s:274); ExitByDoor0EBA_at0 (calls_b20.s:138); ExitByDoor161F_at0 (calls_b20.s:638); DoorWithSecret0EBB_at2 (calls_b33.s:61); StruckDoor12D0_at3 (calls_b36.s:288); StepScrollThenMoveOrFadeOut_at0 (enemies_l8_st11.s:263); SubStepPickupStart05CA6D3 (pickup_b.s:144); +25 |
