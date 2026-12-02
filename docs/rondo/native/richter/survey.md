# Richter Belmont: survey of the decompiled record (read-only)

Root of all `file:line` refs: `src/rondo/object/` (`O/` below) and `src/rondo/include/` (`I/`), in the worktree
`.../.claude/worktrees/vigorous-franklin-ce1ada`. Abbreviations: rs=richter_state.c, rc=richter_climb.c, rf=richter_fall.c,
rh=richter_hurt.c, ro=richter_objects.c, rx=richter_exits.c, pi=player_input.c, pt=player_terrain.c, pl=player_leaves.c,
ps=player_states.c, pb=player_probe_boxes.c, ptp=player_tile_probe.c, pss=player_stage_start.c.

Method caveat: the record holds the CODE and the symbol names, not the table BYTES. Table contents appear only where a
header comment or an inline constant states them. Sizes of tables are "declared" (comment says "N words/bytes") or
"gap" (distance to the next symbol, an upper bound that may include code). Names are the record's.

## 0. Layout facts that the rest depends on

* Richter's player program is an overlay loaded at $A000..$DFFF from disc sectors $1B9..$1C0 (rs:2-5 header). Maria's is the
  same shape from $1DD (sectors $1DD..$1E4). Banks: $A000-$BFFF is bank 6D (sectors 01B9 A000-A7FF, 01BA A800-AFFF,
  01BB B000-B7FF, 01BC B800-BFFF); $C000-$DFFF is bank 6E (01BD C000-C7FF, 01BE C800-CFFF, 01BF D000-D7FF, 01C0 D800-DFFF).
  Proof: `@routine 01BA:68B ... @run 6D:AE8B`; `@routine 01BD:238 ... @run 6E:C238`. Stage overlays live at $8000 in bank 6B.
* The player program is mapped under MPR5/MPR6 by `MapOverlayBanks5And6` (pl:360, `@routine 024D:0A0`, run 6B:80A0) and
  entered through a vector table at $A000 (section 1).
* Object columns (`I/ram.h:111-187`) are 88 entries ($58) wide: slots $00-$57. Slot 0 = Richter. Slots 1-15 are Richter's
  own objects, run by his overlay. Slots $10-$57 are enemies, run by the stage's `RunObjects` (object/object_loop.c:86).
* Field aliasing (the same OBJ column is reused with several names; this is the biggest trap for a port):
  - OBJ_STATE ($27A8) = the state; OBJ_SUBSTATE ($2800) = the step ("step" below). Both for slot 0 and for any object.
  - OBJ_FRAME ($2A68) = the animation frame shown (sprite frame); OBJ_ANIMATION = OBJ_WORK_A ($2EE0) = the animation number;
    OBJ_ANIMATION_AT = OBJ_SCROLL_BAND ($2F38) = step within the animation list; OBJ_HURT_TIMER ($2F90) = frames left on the
    current animation step (the tick's timer; `$FF` = animation stopped, `$FE` = loops, pi:20-22).
  - OBJ_ANIM_TIMER ($3460) on slot 0 = the HIT timer (invulnerability frames; `$80` held off by potion; set from
    HitInvulnerableFrames by hit kind; rs:1722, rs:4900). (On other objects it is the animation-frame timer.)
  - OBJ_HIT_TAKEN ($33B0) = hit kind in bits 0-2 (mask 7), effect bits 4,5,6 (rh:213); OBJ_HEALTH ($32A8) on slot 0 holds the DAMAGE
    of the hit being taken (rs:1659), not his health. His health is zero-page zPlayerHealth ($2098, `I/ram.h:420`).
  - OBJ_LOOP_FLAGS ($30F0) on slot 0 = the item-crash timer (rs:2094; set `$60` by RichterItemCrashFive rs:3359).
  - OBJ_FALL_DRIFT_DELAY = OBJ_WORK_D ($34B8) frames until a fall's small X drift (4 from RichterToFall rs:2839).
  - OBJ_PAD_FORCE_FRAMES = OBJ_WORK_E ($3510), OBJ_PAD_FORCED = OBJ_WORK_F ($3568): forced pad (rs:718).
  - OBJ_STATE_BEFORE_HIT = OBJ_WORK_G ($35C0), OBJ_STEP_BEFORE_HIT = OBJ_WORK_H ($3618), OBJ_HIT_FRAMES = OBJ_WORK_I ($3670),
    OBJ_KNOCK_RIGHT = OBJ_WORK_L ($3778), OBJ_HIT_BY_SLOT = OBJ_WORK_O ($3880) (written by hit test, object/hit_test.c).
  - OBJ_WORK_N ($3828) on slot 0: set 1 at start (rs:1146), 2 while invincible (rs:4900). OBJ_HITBOX_ON ($3250): 1 at start; 0
    during hurt jump (rs:3218). Hitbox columns OBJ_HITBOX_DX/DY/HALF_W/HALF_H ($3930/$39E0/$3988/$3A38) are written every
    frame from AnimationHitbox (rs:718-805).
  - OBJ_FACING_LEFT ($2AC0): 0 right, 1 left. OBJ_SPRITE_FLIP ($2FE8) = doubled facing for other objects (ro:113,191).
* Pad: zPadHeld $20C0, zPadPressed $20C1, zPadPrevious $20C2; bit layout as the record names it: $80 left, $20 right, $10 "down",
  $40 "up", $01 and $02 buttons, $04 select. TRAP: the record's labels look swapped against PC Engine hardware (real pad:
  bit4 up, bit6 down) and against the constants: `PAD_JUMP=0x02, PAD_ATTACK=0x01` (rs:35) while `RichterJumpPressed` tests
  zPadPressed bit 0 (pt:1397) and the item use tests zPadPressed bit 1 + zPadHeld bit 4 (pi:913, ITEM_USE_PRESS=2,
  ITEM_USE_HELD=$10). So bit0 = jump (button I), bit1 = attack/item (button II), bit4 = the direction held for sub-weapon (really UP on
  hardware), bit6 = `RichterUpHeld` = crouch (really DOWN). Verify against the disc before naming in native code.
* Item model: `zField93` ($2093) = item in hand 0..8 (items 0,1 = whip; 2..5 thrown; 6,7,8 special, pi:913-1320);
  `zField94` ($2094) = hearts in BCD; `PlayerAttackKind` ($3BD5) = 0 whip else the item's attack kind (table RichterItemAttacks).
  The item's object is created by storing zField93 into OBJ_KIND of slot 5, 8 or $0B (rs:2738). So item N spawns object kind N.

## 1. Entry points and the object loop

### 1.1 Vector table at $A000 (rs:376-545; all "WAITS: no", each one a JMP)
| vector | routine (file:line) | called by |
|---|---|---|
| A000 | RichterVecFrame -> RichterFrame (rs:376, frame at rs:718) | StagePlayerFrame (system/stage_play.c:84) |
| A003 | RichterVecStart -> RichterStart (rs:389; rs:953) | stage start (system/stage_flow.c:893) |
| A006 | RichterVecApplyMove -> RichterReadColumns (rs:402; pt:655) | "PlayerMoved" in camera.c via pt:2339 |
| A009 | RichterVecC3A7 -> RichterObjects (rs:415; ro:2457) | StagePlayerObjects (stage_play.c:112) |
| A00C | RichterVecC023 -> RichterLeapClearingOthers (rs:428; rs:4585) | StageDeathLeapStart 024D:7D5 |
| A00F | RichterVecC076 -> RichterDeathObjects (rs:441; ro:1953) | StageDeathFall 024D:7DE |
| A012 | RichterVecAnimationSound -> RichterAnimationSound (rs:454; rs:1199) | stage code after start/death |
| A015 | RichterVecCE1D -> RichterClearOthersKeepWhip (rs:467; rs:4643) | stage code (PlayerProgramClearObjects) |
| A018 | RichterVecSetAnimation -> RichterSetAnimation (rs:480; pi:412) | stage fall pose (stage_flow.c:766) |
| A01B | RichterVecAnimationTick -> RichterAnimationTick (rs:493; pi:329) | stage_flow.c:708 |
| A01E | RichterVecApplyVelocity -> RichterObjectApplyVelocity (rs:506; ro:4525) | stage_flow.c:708 |
| A021 | RichterVecWall -> RichterWall (rs:519; pt:422) | camera: PlayerWall (pt:2309) |
| A024 | RichterVecFloor -> RichterFloor (rs:532; pt:1069) | camera: PlayerFloor (pt:2323) |
| A027 | RichterApplyMoveAndPushGoTo -> RichterApplyMoveAndPush at A02A (rs:634, rs:545) | StageSubStepPlay last step (PLAYER_MOVE_RUN) |
Constants for these in `I/ram.h:972-980` (PlayerProgramFrame ... PlayerProgramAnimationTick). `PlayerOvlMoved/Wall/Floor` = A006/A021/A024
(`I/ram.h:309-311`). `abi_RichterApplyMoveAndPushGoTo` checks `resident_at(0xA02A)` to pick Richter vs Maria (rs:652).

### 1.2 Who runs Richter each frame: StageSubStepPlay (system/stage_play.c:486-600, `024D:1BA`, run 6B:81BA)
Order inside one game frame (stage_play.c:497-596):
1. demo pad (StageDemoPadPlay/Record), fade timer, pause toggle; if paused run paused frame instead.
2. INC zWaveCounter ($208B); slow-timer (PlayerSlowTimerLo/Hi $3BE8/$3BE9, set by a hit with bit 6) : while it runs scroll steps are
   cleared and the player runs only on even counts.
3. **Player frame**: JSR $A000 -> `RichterFrame` (rs:718).
4. If `zSubStep` != 0 jump straight to the sub-step handler (death/life-lost/etc).
5. `PlayerAndCameraFrame` (object/camera.c:724): adds push (zPlayerPush $20C9) to the speed, runs the camera mode
   (CameraModeDispatch; modes call `MovePlayerX/Y`, which call the player overlay's wall/floor vectors A021/A024), restores the
   speed, then calls `PlayerMoved` = `RichterReadColumns` ($A006), clears the push bytes. **Richter's actual X/Y motion is done
   here, not in his state handlers**: the handlers only set OBJ_VX/VY.
6. camera step; then (unless slow timer odd) JSR $A009 -> `RichterObjects` (slots 1-15), or the walk to the middle if zField8E bit 7.
7. scroll + `RunObjects` (StepScrollAndRunObjects, object/calls_b48.c:398 / system/stage_frame.c:28): enemy slots $10-$57.
8. hit tests (`HitTestAllObjects`, object/hit_test.c:469; writes OBJ_HIT_TAKEN/OBJ_HIT_BY_SLOT), stage frame
   (`StepStageFrame`, system/stage_tick.c:395; health bar, hearts HUD), map banks.
9. JSR $A027 -> `RichterApplyMoveAndPush` (rs:545): re-reads the five columns, and lets a pushed-on-floor lift him by zFieldCA.
10. then the sub-step table at $822D by zSubStep.
Note frame order: hits from frame N's hit test are seen by `RichterStateFrame` in frame N+1 (OBJ_HIT_TAKEN).

### 1.3 Object slot map (Richter)
| slot | use | evidence |
|---|---|---|
| 0 | Richter himself (not dispatched by kind; run via RichterFrame). OBJ_KIND set to 1 only in the death leap (rs:4585) | rs:718 |
| 1, 2 | "companions": kind 1/2 (hit-flash puff), 3, 4; run by RichterCompanions (ro:2386) via 5-word table RichterCompanionKinds $C340 | ro:2139-2386 |
| 3 | the WHIP, kind 1 (OBJECT_WHIP=3, rs:38; RichterClearWhip rs:1983 = ClearObject(3)) | ro:2573 RichterWhipFrame |
| 4 | the whip's SPARK, kind $16 (RichterWhipSpark ro:2503, frame $7D, animation $1A); also the lead slot of kinds 6/$10 crashes | ro:2503, ro:3594 |
| 5, 8, $0B | thrown-item slots (up to three of items 2-5 at a time; 5 = first), and the one item-crash/lead object | pi:1150, rs:2738 |
| 5-$0F | crash objects ($0B..$13) fill from 5 (RichterReactFillD/B rs:3321/3340; StandStep2 spawns kind $0C in first free slot from 5, rs:2094); kind 6 uses slots 4-15 (ro:3594); kind $0D pieces slots 6-11 (ro:5090) | |
| 1-15 | on death: "pieces" (RichterDeathPieceFrame ro:1915), timers 4x slot | ro:1838 |
| $10-$57 | enemies (not Richter's) | object_loop.c:86 |
Dispatch of slots 3-15: `RichterObjects` (ro:2457) -> `RichterObjectByKind` (ro:2409) sets zRichterObject ($20D9) = slot, indexes
`RichterObjectKinds` $C3BE (23 words, kind 0..22) -> `RichterObjectSlot` (kind 0, empty), `RichterWhipFrame`(1), `RichterKind2Frame`(2),
`RichterKind3Frame`(3), `RichterKind4Frame`(4), `RichterKind5Frame`(5), `RichterKind6Frame`(6), `RichterKind7Frame`(7),
`RichterKind8Frame`(8), `RichterKind9Frame`(9), `RichterKind10Frame`($0A), `RichterKind11Frame`($0B), `RichterKind12Frame`($0C),
`RichterKind13Frame`($0D), `RichterKind14Frame`($0E), `RichterKind15Frame`($0F), `RichterKind16Frame`($10), `RichterKind17Frame`($11),
`RichterKind18Frame`($12), `RichterKind19Frame`($13), `RichterKind20Frame`($14), `RichterObjectSlotLast`($15, a second empty handler,
ro:6513), `RichterKind22Frame`($16 spark, ro:2661). Handler addresses in the `switch` at ro:2425-2452.

### 1.4 Call tree of one frame (input -> state -> animation -> motion -> terrain -> hit)
```
StageSubStepPlay (stage_play.c:486)
 +- JSR $A000 RichterFrame (rs:718)
 |   +- forced pad countdown OBJ_PAD_FORCE_FRAMES/OBJ_PAD_FORCED (rs:731-742)  | else RichterReadPad (pi:34) [PadHistory 4 frames, bit0 steadied]
 |   +- zPadPressed |= PadForcedPress | PadForcedPressB (rs:752-757)
 |   +- push8(OBJ_FRAME); RichterClearPadOverrides (pi:80)  [PadOverrides 4 bytes zeroed]
 |   +- RichterHitWhilePushed (rs:808) -> RichterSpikeBelow (rs:885) -> RichterReadAbove (pt:66) [tile bit $02 = spike -> hit kind 6, damage $10]
 |   +- RichterStateFrame (rs:1591)                                  <-- hit/hurt gate
 |   |    PlayerDying? -> RichterDyingStep (rs:1235)
 |   |    below map (OBJ_Y_HI==1 or Y_LO==$FF) -> RichterDie (rs:1309) -> RichterDeathSound (rs:1334) -> FadeAndStopSound + SoundCommand $60
 |   |    RichterInvincibleTick (rs:4900) [PlayerInvincibleTimer]
 |   |    OBJ_ANIM_TIMER (hit timer) countdown; OBJ_HIT_TAKEN -> health -= OBJ_HEALTH (zPlayerHealth)
 |   |      -> RichterHitReact (rs:1722) [OBJ_STATE:=9, step 0, save old state/step in WORK_G/H] -> RichterStartHitScript(8)
 |   |      -> RichterOutOfHealth (rs:1699) -> PlayerKeepsLastPoint? else zSubStep=4 + SoundCommand $64
 |   |    hold ("blink") presses: PlayerHeld/PlayerHeldCount, 8 presses frees (`after_hit` rs:1509)
 |   |    dispatch PlayerStateHandlers $A27E[OBJ_STATE*2] (13 words) -> state handler (section 2)
 |   |         handler: RichterReadColumns/RichterFloorCheck (terrain) -> transitions -> RichterAnimationTick/Wait (animation)
 |   |                  -> set OBJ_VX/VY (speed tables) ; MOTION itself happens later in PlayerAndCameraFrame (camera.c:724)
 |   +- RichterCheckTurnWindow (pi:511) -> PlayerDoorReady ; RichterCheckItemHearts (pi:690) -> RichterItemReady
 |   +- if OBJ_FRAME changed: RichterAnimationSound (rs:1199) -> StartListChannelKind2(AnimationSounds[frame], channel 7)
 |   +- hitbox: AnimationHitboxIndex[OBJ_FRAME] -> AnimationHitbox (4 bytes) -> OBJ_HITBOX_* (rs:786-790)
 +- (zSubStep==0) PlayerAndCameraFrame (camera.c:724) -> MovePlayerX/Y -> PlayerWall -> RichterWall (pt:422)/PlayerFloor -> RichterFloor (pt:1069)
 |                                                    -> PlayerMoved -> RichterReadColumns (pt:655) fills RichterColumnHit/Row/X
 +- JSR $A009 RichterObjects (ro:2457): RichterCompanions (slots 1-2) then slots 3..$0F by kind (whip, items, crashes)
 +- RunObjects (enemies) ; HitTestAllObjects (writes OBJ_HIT_TAKEN on slot 0 and the whip's OBJ_HIT_BY_SLOT)
 +- JSR $A027 RichterApplyMoveAndPush (rs:545) -> RichterReadColumns + RichterLiftByColumn (pt:2103) if push on floor
```
Death path (zSubStep 5/other): stage calls A00C `RichterLeapClearingOthers` (rs:4585: ClearObject 1-15, sound list $60, script 1/$0B,
Y speed $FE80, X speed by facing from RichterLeapSpeeds $C072, animation $22), then each frame A00F `RichterDeathObjects` (ro:1953) ->
`RichterDeathFrame` (ro:1838) + 15 `RichterDeathPieceFrame` (ro:1915) with 4 state handlers (table RichterDeathPieceStates $C13D).
Start: A003 `RichterStart` (rs:953) with zField8A (0..3): RichterStartNew (rs:1106, zField93=0, zField94=$10 hearts)
-> RichterStartHealth (rs:1127, zPlayerHealth=$5C) -> RichterStartClear (rs:1146, clears $3BC0..$3BFF + zero page pad block,
RichterClearKeepPlace, hitbox_on=1, WORK_N=1, ANIM_TIMER=1) -> RichterStartStand (rs:1174, PlayerItemFirstUse=1, RichterStand) ->
RichterAnimationSound. Each runs on into the next.

## 2. The state machine

State is OBJ_STATE (slot 0, $27A8), step is OBJ_SUBSTATE ($2800). Dispatch: `RichterStateFrame` reads `PlayerStateHandlers` ($A27E, 13
words by OBJ_STATE; `after_hit` rs:1509, `state_handler_shim` rs:1459, switch rs:1474-1498) after the hit/death/invincibility gate. The 13 words, from the switch:
state0 $A3D6, 1 $A739, 2 $A85E, 3 $ABBD, 4 $A963, 5/6 $AF54, 7/8 $B1B6, 9 $B227, 10 $AE5E, 11/12 $ABBD (state-to-handler pairing of 5/6, 7/8, 11/12
and 10 comes from each routine's header: "States 5 and 6" rc:640, "States 7 and 8" rc:653, "States 3, 11 and 12" rf:1295,
"State 10" rf:565; the table bytes themselves are not in the record). Constants naming states: rs:35-40 (`STATE_STAND 0, WALKING 1, CROUCH 2, AIR 3,
FALL 4, DYING 9` - `STATE_DYING` is really the HURT state 9, also used while dying; STATE_CLIMB_LOW_EDGE 5, LOW_OPEN 6, HIGH_EDGE 7, HIGH_OPEN 8).
Step selector helper: `RichterStepIndex` (rs:2222; `MariaStepIndex` rs:2255 identical) returns OBJ_SUBSTATE (the callers double it).
Also: PlayerStateHandlers is read by state, but step tables are read by step. Everywhere a state "ends" it calls `RichterStand` (rs:3878).

Global per-frame vars (all in PlayerVarsBlock $3BC0-$3BFF, cleared by RichterClearWork rs:997; `I/ram.h:292`): PlayerAttackKind $3BD5,
PlayerItemFirstUse $3BD6, PlayerDoorReady $3BD7, TimeSlowMode $3BD8, PadOverrides $3BD9-$3BDC (4 bytes), PadForcedPress $3BDD, PlayerInvincibleTimer
$3BDE, PadForcedPressB $3BDF (also the "latched buttons"), RichterItemReady $3BE0, PlayerWhipStruck $3BE1, PlayerHeld $3BE2, PlayerHeldCount $3BE3,
PlayerSlowTimerLo/Hi $3BE8/$3BE9, StageHitReport $3BEB-$3BEE, PlayerKind7Caught $3BEF, PlayerStartPose $3BF0, PlayerJumpKind $3BF1 (bit7 jump the way he
faces, bit0 knock-back), PlayerDying $3BF4, PlayerDyingTimer $3BF5, PlayerAnchorObject $3BF6, PlayerKeepsLastPoint $3BF7, PadHistory $3BF8-$3BFB,
PlayerClimbReach $3BD2, PlayerMayLeaveTop $3BD3, PlayerClimbLandFacing $3BD4, RichterColumnHit $3BC3-$3BC7, RichterColumnRow $3BC8-$3BCC, RichterColumnX $3BCD-$3BD1.
Zero page: zPadHeld $20C0, zPadPressed $20C1, zPadPrevious $20C2, zFieldC4 $20C4 (climb counter, "cleared on starting to climb"; rc:33 RichterClimbBack
counts it to 7), zFieldC6 $20C6 (air-turn counter, cleared on knock-back/jump, rs:3502,3547), zPlayerPush $20C9, zFieldCA $20CA (push lift depth), zPlayerPushDepth $20CB,
zPlayerHealth $2098, zField93 $2093 (item), zField94 $2094 (hearts BCD), zField8A $208A (how stage starts), zSubStep $2038, zRichterObject $20D9.

### State 0 - STAND (`RichterStateStand` rs:2280; steps via `PlayerStandHandlers` $A3DB, 3 words)
* Step 0 `RichterStandStep0` (rs:2394). In order: RichterReadColumns -> RichterHasNoFooting (pt:1438) -> no floor = `RichterToFall` (rs:2839: state 4 step 0, anim $10,
  VY=$0300, OBJ_FALL_DRIFT_DELAY=4, X speed 0, pad overrides off); `RichterJumpPressed` (zPadPressed bit0) -> `RichterToAir` (rs:3547); `RichterLandOnFloor`;
  `RichterTryItemCrash` (pi:776; SELECT press) -> `RichterToHurtAir`; `RichterUseItem` (pi:913) -> `RichterAttack` (rs:2782); `RichterLedgeCheck` (pt:1775) ->
  `RichterClimbStart` (rs:3905); `RichterUpHeld` (zPadHeld bit6) -> `RichterCrouch` (rs:2671: state 2 step 3 anim $0C); zPadHeld bit4 or PlayerStartPose -> OBJ_FRAME:=$47 (look
  down); else `RichterAnimationTick`; right ($20)/left ($80) -> `RichterStartWalk` (rs:2540: state 1 step 0, animation 0, or $32 backstep when button bit1 held).
* Step 1 `RichterStandStep1` (rs:1881) attack: ReadColumns, no footing -> `RichterFallAttacking` (rf:389); OBJ_ANIMATION_AT<3 -> `RichterTurnOnPress` (rs:1808);
  PlayerAttackKind==0 with whip (slot 3 OBJ_KIND==1) and OBJ_ANIMATION_AT<6 and up held -> OBJ_ANIMATION:=6, state 2 (crouch attack); then `RichterAnimationWait` (pseudo-wait);
  at end PlayerAttackKind:=0, `RichterStand`.
* Step 2 `RichterStandStep2` (rs:2065) / `RichterStandStep2Timer` (rs:2094): the item-crash step. Timer = OBJ_LOOP_FLAGS (starts $60). Turns with zPadHeld; while timer runs: (state 0)
  fall check; jump -> RichterToAir (state 0) or `RichterUpWhipLeft`/`Right` (rs:3125/3177, states <7 / >=7); else AnimationTick and spawns object kind $0C
  (CRASH_OBJECT) into first free slot from 5. At 0: PlayerItemFirstUse++ then RichterStand (state 0) or `RichterEndItemCrash` (rs:4544) for climb states.
  RichterStandStep2 runs on into the Timer routine; climb steps jump into the Timer.

### State 1 - WALK (`RichterStateWalk` rs:3721; no steps)
RichterReadColumns+RichterFloorCheck; if no floor, OBJ_Y_LO++ and again (one pixel lower), else RichterToFall; then jump / item crash / use item / ledge / up(crouch) as in stand; else
RichterAnimationTick; zPadHeld toward facing keeps walking (RichterSpeedWalk); the other way with button bit1: `RichterStartWalk` backstep (anim $32, `RichterSpeedBackstep`); else stand.
Speed setters: `RichterSpeedWalk` (rs:2616, table WalkSpeeds $A490), `RichterSpeedJump` (rs:2635, JumpSpeeds $A4AA), `RichterSpeedBackstep` (rs:2653, BackstepSpeeds $A4A6) -
each writes OBJ_VX_LO/HI from a word by OBJ_FACING_LEFT (helper `speed_by_facing`, rs:2588).

### State 2 - CROUCH (`RichterStateCrouch` rs:4193; `RichterCrouchHandlers` $A864, 5 words by step)
* step 0 `RichterCrouchStep0` (rs:4285): fall? -> RichterToFall; jump; item crash; use item -> `RichterCrouchAttack` (rs:4327; anim 6, step 1); up released -> anim $0D, step 4;
  left/right alone turns him (zPadPressed bits 7/5).
* step 1 `RichterCrouchStep1` (rs:4356) attacking from crouch (OBJ_ANIMATION_AT vs 3 and 6; ends anim $0E, step 0; fall -> $A9DD RichterFallAttacking).
* step 2 = the RTS at $A8AA (nothing). step 3 `RichterCrouchStep3` (rs:4401) crouch end (pad overrides off, anim wait, back to step 0).
* step 4 `RichterCrouchStep4` (rs:4439) rising: AnimationWait then RichterStand.
Also entered at step 3 from `RichterCrouch` (rs:2671).

### State 3 (+ 11, 12) - AIR (`RichterStateAir` rf:1295; `RichterAirSteps` $ABC3, 4 words)
* step 0 `RichterAirStep0` rf:1188 plain jump/knock: PlayerJumpKind; scroll band OBJ_ANIMATION_AT; new press of button -> `RichterKnockBack` (rs:3502; anim $31, VY=$FDC0 (KNOCK_RISE), X by KnockSpeeds $A6C1);
  `RichterAirControl` (rf:331) turning in air using zFieldC6 and RichterAirTurnSpeeds $AB85 ($00D5/$FF2B); landings (`RichterLand*`) and `RichterDebrisOnMarkedColumns` (rf:22);
  `RichterFallGravity` (rs:4771, +$38 to VY, cap $0700); `RichterAnimationTick`; `RichterUseItem` -> `RichterAirAttack` (rf:1019) -> `RichterAttackWithAnimation`.
* step 1 `RichterAirStep1` rf:1126 attack in air (as above, ends frame $12 step 0). * step 2 `RichterAirStep2` rf:479 hurt-jump/crash fall until animation ends, script $0C, OBJ_ANIM_TIMER $40, step 3.
  * step 3 `RichterAirStep3` rf:509 two-frame flicker by bit 1 of OBJ_HURT_TIMER (RichterAirStep3Frames $AAFD), ends with script 9, the item's animation (RichterAirStep3Animations $AAFF, by zField93) and hitbox on.
* Jump entry: `RichterToAir` (rs:3547: PlayerMayLeaveTop=0, PadForcedPressB=0, zFieldC6=0, state 3 step 0, `RichterJumpSpeed` rs:3618 = VY $FB50 + `RichterLiftThree` rs:3642 lift 3px; with left/right held anim $02 and
  sets PlayerJumpKind bit7 if the jump goes the way he faced; else anim $0A).
* Hurt-jump entry: `RichterToHurtAir` (rs:3218: state 3 step 2, anim $23, OBJ_ANIM_TIMER=$FF, OBJ_HITBOX_ON=0, sound $65, then per-item reaction from HitReactionHandlers $A621 (9 words by zField93):
  0 `RichterReactFillD` (all slots from 5 = kind $0D), 1,2 `RichterReactFillB` (kind $0B), 3 `RichterReact12`, 4 `RichterReactE` (kind $0E in slot 5), 5 `RichterItemCrashFive` (rs:3359: state 0 step 2, anim $2A, OBJ_LOOP_FLAGS=$60),
  6 `RichterReact10`, 7 `RichterReact11` (kind $11, hit timer $60), 8 `RichterReact13`).
* Ledge-hurt entries `RichterLedgeHurtA/B` (rs:2907/2943; anim $2B/$2C, nudge tables LedgeNudge $A5EE / LedgeNudgeB $A5F0) and `RichterUpWhipLeft/Right`,
  `RichterNudgeBJump` (rs:3146): jump up off a ledge at VY=$FAC0.

### State 4 - FALL (`RichterStateFall` rf:1041; step 0 plain, step 1 attacking; no step table)
Landing check (column answers 0) -> `RichterLandOnColumn` (rf:998) -> `RichterLand` (rf:963) -> hard (`RichterLandHard` rf:882: slots 1,2 -> kind 4, sound 2, state 10 anim 7, or crouch) / attacking (`RichterLandAttacking` rf:847)
/ `RichterStand`. Marked floor/ground: `RichterOnMarkedFloor` (rs:4680) / `RichterOnMarkedUnderFeet` (rf:185) -> `RichterLandOnMarked(Feet)` (rf:823/803: climb a mark beside him: states 5-8 via RichterClimbLand* tables).
Drift: after OBJ_FALL_DRIFT_DELAY frames, X speed from RichterFallDriftSpeeds $AA0D ($0040,$FFC0). Gravity here is its own `FALL_PULL_LO=$48` (rf:103,1093) cap 7.xx; elsewhere RichterFallGravity $38 (rs:45).
Step 0 allows item use (-> RichterAirAttack); step 1: attack to end then frame $12, step 0.

### State 10 - LAND CROUCH (`RichterStateLandCrouch` rf:565, run 6D:AE5E, no steps)
Hard landing: fall if no footing; else land, ledge check, stop X, AnimationWait; at end state 2 step 0.

### States 5,6 (climb low) and 7,8 (climb high)
`RichterStateClimbLow` rc:640 (table RichterClimbLowSteps $AF5A, 6 words by step) and `RichterStateClimbHigh` rc:653 (RichterClimbHighSteps $B1BC, 6 words).
Step handlers (rc `climb_step` switch rc:600): 0 `RichterClimbLowStep0` rc:346 / `RichterClimbHighStep0` rc:389; 1 `RichterClimbStep1` rc:413 (item crash on the climb);
2 `RichterClimbReach` rc:467 (move toward PlayerClimbReach one pixel a frame; then step 3 frame 6, or for 7/8 step 0 anim 8); 3 `RichterClimbPullUp` rc:538 (low) / `RichterClimbStandTimer` rc:588 (high);
4 `CountDownThenStand` (pl:563; OBJ_HURT_TIMER countdown then RichterStand); 5 `RichterClimbStandTimer`. Entry `RichterClimbStart` (rs:3905: from the ledge check, state 5/6 low or 7/8 high, step 2, PlayerClimbReach set).
Helpers: `RichterClimbPad` rc:96 (tables RichterClimbPadOn* $B017/$B01B/$B01F, RichterClimbPadBack* $B023/$B027/$B02B), `RichterClimbBack` rc:33 (zFieldC4 counts 7; RichterClimbBack{Animations $B02F,Frames $B033,Facings $B037,States $B03B}),
`RichterClimbOn` rc:70 (RichterClimbAnimations $B03F), `RichterClimbStepSpeed` rc:153 (8 bytes at $AF8F: X hi/Y hi pairs), `RichterClimbAttack` rc:205, `RichterTurnOnPad` pl:684.
`RichterEndItemCrash` rs:4544 (RichterCrashEndFrames $B1A6, RichterCrashEndAnimations $B1A8); `RichterCrashFrame` rs:4835 (RichterCrashFrames $AF4C).

### State 9 - HURT (`RichterStateHurt` rh:1252; `RichterHurtSteps` $B22D, 12 words by step)
Entered by `RichterHitReact` (rs:1722; OBJ_WORK_G:=old state, OBJ_WORK_H:=old step, OBJ_STATE:=9, step 0, script 8). Steps (switch rh:1272-1295): 0 `RichterHurtStart` rh:731 (reads RichterHurtByState $B2C1, 13 words by old state: `RichterHurtFromStand` rh:501, `RichterHurtFromCrouch` rh:530, `RichterHurtInAir` rh:560, `RichterHurtWhileClimbing` rh:613 (+ClimbKindFive rh:579), `RichterHurtKindThree` rh:666 ($FE50/$FC50 up, X from RichterThrowSpeedsX $B435), `RichterHurtKindFour` rh:706 ($F980 up, $0380 right));
1 `RichterHurtSlideStart` rh:996; 2,4,5 `RichterHurtKnocked` rh:1165 (knock speed RichterKnockSpeedsX $B5AA $FF00/$0100; gravity; landing: `RichterHurtLandOnMarked(Feet)` rh:1119/1142); 3 `RichterHurtResume` rh:341 (RichterHurtResumeFrames $B5D5; gives back old state/step); 6 `RichterHurtDownStep` rh:1044 (anim $1E); 7,9 `RichterHurtThrown` rh:827 (RichterThrownLandSpeedsX $B4C1 $FE00/$0200); 8,$0A `RichterHurtThrownLanded` rh:924; $0B `RichterHurtSlide` rh:965.
Hit effect helpers: `RichterHitEffects` rh:213 (OBJ_HIT_TAKEN bit4 = slots 1-2 emptied + script $0A; bit5 = sound $12 + PlayerHeld++ + script 1; bit6 = sound $24, PlayerSlowTimer=$01FF, script $17), `RichterHitSoundAndEffects` rh:302 (sound $62), `RichterReplaceSlotsOneTwo` rh:51 / `RichterClearSlotKindFour` rh:29 (slots 1,2 to kind 4), `RichterHurtLandSound` rh:94 (sound $4A), `RichterHurtToCrouch` rh:187.
Hit gate details are in `RichterStateFrame` (rs:1591): hit kind 5 ignored unless PlayerMayLeaveTop; OBJ_ANIM_TIMER:=$30 after a hit taken (HIT_TIMER_TAKEN); spike (kind 6) comes from RichterHitWhilePushed/RichterSpikeBelow with damage $10.

### Death / dying (PlayerDying $3BF4 != 0)
`RichterDie` rs:1309 (health 0, PlayerDying++, PlayerDyingTimer=$60, StopX, OBJ_STATE:=9, RichterDeathSound), then every frame `RichterDyingStep` rs:1235 (holds still, OBJ_FRAME=0, counts the timer, clears slots 1..15 when it ends; zSubStep:=5, PlayerDoorReady 0, PlayerDying 0, script 9). Out of health without the last-point flag: zSubStep:=4, SoundCommand $64 (`out_of_health` rs:1574).
Invincibility (potion): `RichterInvincibleTick` rs:4900 (PlayerInvincibleTimer, marks table RichterInvincibleMarks $B798 (6), scripts RichterInvincibleScripts $B792 (6), sounds $31/$32).
Blink (hold) presses: PlayerHeld, PlayerHeldCount; 8 presses (BLINK_PRESSES) frees him with script 9.

### Quick state/step matrix (state -> handler -> steps -> fields it writes)
| state | handler (line) | steps | main fields written | animations (OBJ_ANIMATION) |
|---|---|---|---|---|
| 0 stand | RichterStateStand rs:2280 | 0 still, 1 attack, 2 item crash | OBJ_SUBSTATE, OBJ_ANIMATION, OBJ_FRAME(look down $47), PlayerAttackKind, PlayerItemFirstUse, OBJ_LOOP_FLAGS | 1 stand, $47 look-down, per-kind RichterAttackAnimations $A51D, $2A crash-five, $22 leap |
| 1 walk | RichterStateWalk rs:3721 | none | OBJ_VX_*, OBJ_FACING_LEFT, OBJ_Y_LO (+1 probe), OBJ_ANIMATION | 0 walk, $32 back-step |
| 2 crouch | RichterStateCrouch rs:4193 | 0,1,(2),3,4 | OBJ_SUBSTATE, OBJ_ANIMATION, zPadHeld/Pressed reads | $0C crouch-down, $0E crouched, 6 crouch attack, $0D rise |
| 3 air (+11,12) | RichterStateAir rf:1295 | 0..3 | OBJ_VY_*, OBJ_VX_*, PlayerJumpKind, zFieldC6, OBJ_ANIM_TIMER, OBJ_HITBOX_ON | $0A plain, $02 moving, $31 knock, $23 hurt-air, $2B/$2C ledge crash, $12 frame |
| 4 fall | RichterStateFall rf:1041 | 0,1 | OBJ_VY_*, OBJ_FALL_DRIFT_DELAY, OBJ_VX_* | $10 fall |
| 5,6 climb low | RichterStateClimbLow rc:640 | 0..5 | OBJ_STATE (5<->6 turn), PlayerClimbReach, zFieldC4, PadOverrides | RichterClimbAnimations $B03F |
| 7,8 climb high | RichterStateClimbHigh rc:653 | 0..5 | same | same |
| 9 hurt | RichterStateHurt rh:1252 | 0..$0B | OBJ_STATE_BEFORE_HIT/STEP_BEFORE_HIT/HIT_FRAMES/KNOCK_RIGHT, OBJ_VY/VX, PlayerHeld | $1E down, $1F throw, $20/$21 landed, $46 frame, $72 frame |
| 10 land-crouch | RichterStateLandCrouch rf:565 | none | OBJ_STATE:=2 at end | 7 |
Constants: the record names OBJ_STATE 9 `STATE_DYING` (rs:37-40) even though it is the hurt state; PlayerDying is a separate flag.

## 3. Tables read by the code
Notation: ADDR (ram.h line) | size | meaning | sector (bank). "decl" = size from comment, "gap" = distance to next symbol (upper bound, may include code).
Sector by address: A000-A7FF 01B9 (6D); A800-AFFF 01BA (6D); B000-B7FF 01BB (6D); B800-BFFF 01BC (6D); C000-C7FF 01BD (6E); C800-CFFF 01BE (6E); D000-D7FF 01BF (6E); D800-DFFF 01C0 (6E).
Maria's twins sit at fixed offsets above Richter's: column offsets +$31C (pt:321 MARIA_COLUMN_OFFSETS), wall tables +$31C (pt:388 MARIA_TABLES), turn states +$327 ($B72D->$BA54), animation lists +$322 ($BC1B->$BF3D), item tables +$4FD (pi:736), object animations +$344 ($DA99->$DDDD).

### 3.1 Player (slot 0)
| addr (ram.h) | size | meaning |
|---|---|---|
| $A0FF PlayerFootYByState (446) | decl "by state"; gap 23 (A0FF..A116; real size <= $10) | how far above position the spike probe reads (rs:885) |
| $A116 PlayerStartHandlers (447) | 4 words (decl) | entries RichterStartNew/Health/Stand/Clear by zField8A (rs:953) |
| $A27E PlayerStateHandlers (448) | 13 words (decl) | state -> handler (see section 2) |
| $A2DC HitInvulnerableFrames (449) | 8 bytes (hit kind & 7) | frames of invulnerability after a hit (rs:1722) |
| $A3DB PlayerStandHandlers (450) | 3 words | stand steps 0,1,2 |
| $A490 WalkSpeeds (451) | 2 words by facing | walk X speed |
| $A4A6 BackstepSpeeds (452) | 2 words | back-step X speed |
| $A4AA JumpSpeeds (453) | 2 words | jump X speed by facing |
| $A51D RichterAttackAnimations (454) | by PlayerAttackKind (gap 209) | standing attack animation (rs:2782) |
| $A5EE LedgeNudge / $A5F0 LedgeNudgeB (455-456) | 2 bytes each by facing | X nudge off a ledge |
| $A621 HitReactionHandlers (457) | 9 words by zField93 | item-crash/hurt-air reaction (rs:3218) |
| $A6C1 KnockSpeeds (458) | 2 words by facing | knock-back X speed (rs:3502) |
| $A864 RichterCrouchHandlers (491) | 5 words by step | crouch steps |
| $AA0D RichterFallDriftSpeeds (589) | 2 words ($0040, $FFC0) | fall drift X |
| $AAFD RichterAirStep3Frames (590) | 2 bytes by OBJ_HURT_TIMER bit 1 | air step 3 flicker frames |
| $AAFF RichterAirStep3Animations (591) | 9 bytes by zField93 | animation ending air step 3 |
| $AB85 RichterAirTurnSpeeds (592) | 2 words ($00D5, $FF2B) | X speed after turning in the air |
| $ABC3 RichterAirSteps (588) | 4 words | air step handlers |
| $AC81 RichterAirAttackAnimations (593) | by attack kind | air attack animation |
| $AD08 RichterLandAttackAnimations (594) | 4 bytes | animation a landing-while-attacking continues with |
| $AD0C RichterClimbLandAttackAnimations (595) | by kind*2 + (state-5)/2 | climb landing while attacking |
| $AE42/$AE46/$AE4A RichterClimbLandStates/Frames/Animations (596-598) | 4 bytes each | state/frame/anim a landing on a marked floor takes (by facing +2 other side) |
| $AE4E RichterClimbLandStepsRight / $AE56 ...Left (599-600) | 8 bytes each | how far right/left the landing moves him by RichterColumnX |
| $AF4C RichterCrashFrames (769) | 14 gap | item crash frame by pair of states and attack kind |
| $AF5A RichterClimbLowSteps (564) | 6 words | states 5/6 steps |
| $AF8F RichterClimbStepSpeeds (565) | 8 bytes | X-hi/Y-hi step speeds by (state-5)*2 |
| $B017..$B02B RichterClimbPadOn/OnAcross/OnUpDown, PadBack/BackAcross/BackUpDown (566-571) | 4 bytes each | pad directions that go on / turn back, by state-5 |
| $B02F/$B033/$B037/$B03B RichterClimbBack{Animations,Frames,Facings,States} (572-575) | 4 bytes each | the way back |
| $B03F RichterClimbAnimations (576) | 4 | climb's first animation of two |
| $B09E RichterClimbLowOffsets (577) | by state | RichterReadAtOffset offset of the look below |
| $B1A0/$B1A2/$B1A4 RichterClimbReachFacings/PullSteps/PullPads (578-580) | 2 bytes each | reach ends |
| $B1A6/$B1A8 RichterCrashEndFrames/Animations (496-497) | 2 each (+ gap 20) | crash end |
| $B1BC RichterClimbHighSteps (581) | 6 words | states 7/8 steps |
| $B22D RichterHurtSteps (582) | 12 words | hurt steps |
| $B2C1 RichterHurtByState (583) | 13 words | hit start by old state |
| $B37D RichterClimbStepsHurtAsStanding (584) | 6 bytes | climb steps taken as standing hit (2..4) |
| $B428 RichterHurtFromAirStates (585) | 13 bytes | 1 for states 3,4,11,12 |
| $B435 RichterThrowSpeedsX / $B4C1 RichterThrownLandSpeedsX (586-587) | 2 words each ($FD80,$0280 / $FE00,$0200) | throw X speeds by OBJ_KNOCK_RIGHT |
| $B5AA RichterKnockSpeedsX (505) | 2 words ($FF00, $0100) | knock speed |
| $B5D5 RichterHurtResumeFrames (506) | 4 bytes by (state-5)/2 | hurt frame to show on resume |
| $B72D RichterTurnStates (492) | 13 bytes by state | whether a state lets him turn at screen middle (PlayerDoorReady; used by pi:511) |
| $B792/$B798 RichterInvincibleScripts/Marks (489-490) | 6 each | flashing script at each invincibility mark |
| $B7B1 RichterProbeOffsets (507) | pairs (X,Y) | RichterReadAtOffset point offsets (pl:788) |
| $B84D RichterItemCosts (493) | 9 BCD bytes by item | hearts to use item (pi:690) |
| $B856 RichterItemCrashLists / $B85F RichterItemCrashScripts (494-495) | 9 each | sound list (channel 6) / script (slot 6) of each item's crash (pi:776) |
| $B949 RichterItemUseHandlers (499) | 9 words | how using each item goes |
| $BA0B RichterItemThirdCosts / $BA14 SecondCosts / $BA1D UseCosts / $BA26 UseLists / $BA2F UseScripts (500-504) | 9 each | thrown item hearts with 2/1 out; use cost; sound list; script |
| $BA38 RichterItemAttacks (601) | 9 | attack kind of each item (0 = whip) -> PlayerAttackKind |
| $BB4D RichterColumnOffsets (476) | 10 (5 columns x 2 facings) | probe column X offset (pt:280) |
| $BB57 RichterWallReach (477) | 2 | wall probe reach by side |
| $BB59 RichterWallLift / $BB5F RichterWallLiftHigh (478-479) | 6 + 6 | wall probe Y offsets, low and high byte, by column (6 points) |
| $BB65 RichterWallPushBits (480) | 2 | zPlayerPush bit that counts as a wall by side |
| $BC1B AnimationLists (488) | pointers (gap 627) | Richter's animations: word per animation, each a list of (frame, time) pairs; $FF stop, $FE loop (pi:20-22) |
| $BE8E AnimationSounds (459) | 1 byte per animation (gap 122) | sound list started on channel 7 when OBJ_FRAME changes (rs:1199) |
| $BF08 AnimationHitboxIndex (460) | 1 byte per frame (gap 124) | hitbox index by frame (rs:786) |
| $BF84 AnimationHitbox (461) | 4 bytes each: DX, DY, HALF_W, HALF_H | hitbox (gap 71 lists ~17 entries before the next symbol; rest is not named) |
| $BFCB RichterObjectSpeedsY / $BFEC RichterObjectSpeedsX (508-509) | words by entry | speeds for SetVelocityYFromTable/XFromTable (pl:421/476) |
| $C072 RichterLeapSpeeds (498) | 2 words by facing | death leap X speed |
Also read from the stage overlay (not Richter's): StageClearBit* , TileHandlers $971A.., and TerrainProbes $CBE0 (I/ram.h:475) - see section 4.

### 3.2 Objects (slots 1-15)
| addr | size | meaning |
|---|---|---|
| $C13D RichterDeathPieceStates (510) | 4 words | death piece state handlers (ro:1915) |
| $C1E8 / $C1F8 / $C218 / $C228 (511-514) | 16 / 32 / 16 / gap | death piece Y speed low byte (high $FF) / X speed word / X offset / Y offset by slot |
| $C2EF / $C2F3 (515-516) | 4 each | companion kind 1 place offsets (Y, X) by slot-1 and zFrameTick bit1 |
| $C340 RichterCompanionKinds (517) | 5 words | slots 1,2 handlers by kind |
| $C386 / $C396 (518-519) | 16 / 40(gap) | kind 4 companion offsets / index by player state |
| $C3BE RichterObjectKinds (520) | 23 words | slots 3-15 handlers by kind |
| $C4EB RichterChargePads / $C4F9 RichterFlashFlags (759-760) | 14 / 12 | charge press by facing / flash attribute by OBJ_WORK_D-$0E |
| $C505 RichterWhipAnimations (521) | by state (13 bytes, $FF none) | whip animation by player state |
| $C653 RichterKind3States (522) | 5 words | kind 3 states |
| $C7C7/$C7FD/$C7FF/$C80F/$C813 (523-527) | 4 / 2 / 16 / 4 / 2.. | kind 3 deflect speeds / edge screens / animations by count high nibble / eases / top speeds |
| $C85E RichterKind5States / $C866 SpeedsY (528-529) | 4 words / words by place among three | kind 5 |
| $C98D RichterBounceSpeedsX (530) | 2 words | bounce by facing |
| $C997 RichterKind6States (531) | 7 words | kind 6 |
| $CA87 RichterKind6Places / $CAB7 RichterKind6Timers (532-533) | 4 bytes x 12 slots / 2 words x 12 | kind 6 place and timers by slot-4 |
| $CB5F RichterKind7Frames (534) | by player state | kind 7 frame |
| $CB72 RichterKind4States (535) | 6 words | kind 4 |
| $CE0F RichterKind4WallReach (538) | 2 words | kind 4 wall reach by facing |
| $CE19 RichterKind10States (539) | 2 words | flames ($0A) |
| $CF12 RichterKind11States, $CF57 Wobble, $CF5F WobbleSteps, $CFFF Angles (541-544) | 2 words / 8 / ~ / by slot | kind $0B |
| $D025 RichterKind6Angles (545) | by slot | kind 6 circle start angle |
| $D065 RichterKind12States (546), $D0A0 Across (547), $D0A4 Drops (548) | 4 words / 2 words / 3 words | kind $0C |
| $D133 RichterKind8Delays, $D1DE RichterKind8Path (549-550) | by slot / 4 bytes by count | kind 8 chain |
| $D2E4 RichterKind13States, $D392 ReachA, $D396 ReachB, $DD48 Lists (551-554) | 4 words / 2 words / 2 words / words by frame-$6E | kind $0D |
| $D569 RichterKind15Frames, $D56D RichterKind14Drops (555-556) | 4 / 4 bytes by count | kinds $0F / $0E |
| $D5B3 RichterKind16States (557) | 7 words | kind $10 |
| $D6EA RichterKind17Attributes (558) | 2 | kind $11 |
| $D6F2 RichterKind18States, $D843 Sounds (559-560) | 7 words / 2 | kind $12 |
| $D875 RichterKind19States, $D8D4 Pulls (561-562) | 3 words / 2 words | kind $13 |
| $DA2F RichterKind20Angles (563) | by slot | kind $14 |
| $DA99 RichterObjectAnimations (761) | a word per animation (gap 687) | animation lists of Richter's objects |
| $DD56 RichterFrameHitboxes (762) | per frame (gap 146) | hitbox row per object frame, 0 none |
| $DDE8 RichterObjectHitboxes (763) | 4 bytes each: OBJ_3930, 39E0, 3988, 3A38 | object hitboxes |

### 3.3 Tables of overlays that Richter's files read at stage-overlay addresses (bank 6B, $8000-$9FFF)
* Tables read from the stage overlay (bank 6B), not Richter's own: the terrain lookup (`ProbeBoxes*`, section 5) reads a per-overlay probe table
  (`TerrainProbes` $CBE0 for the 050D group; for 05BF's group the table sits at one of 13 addresses: 05C0 $BCEC, 0720 $C0D4, 0880 $C251, 09E0 $C186, 0B40 $B38E, 0CA0 $C1A5, 0E00 $AF23, 0F60 $B01F, 10C0 $C511, 12D0 $D09B, 13F0 $C4B9, 16C0 $BDA9, 18D0 $C285; pb:31,70,109,148,187,226,265,304,343,382,421,460,499).
* `ProbeTileRead9991` (ptp, 05C0:191, run 6B:9991) reads the handler table at $9A2C (attributes $80-$9B; `PROBE_HANDLERS`, ptp:18) and calls handlers 9A93/9AA7 (tables $9AEF/$9AF7) and 9C82..9CC3.
* `StepStageTable9C20` (pl:391) reads a table at $9C20; `LoadRecordThenFrameByKind` (pl:932) reads two bytes at $9CFD; `ps` flash object reads $9CFD/$9CFF (FLASH_FRAMES/FLASH_LISTS, ps:19).
* The tile attribute bits as Richter's code uses them (ground answer in RichterColumnHit): $01 solid under (rs RichterSolidUnderColumn pt:1241), $02 spike (rs:885) and the wall answer (pt:422, WALL_ANSWER=2), $04 climb/ladder edge (rs CLIMB_EDGE_BIT, pt TILE_LADDER_BITS $05), $08 debris-marked column (rf:22), $20 marked/ledge (RichterOnMarkedFloor rs:4680; TILE_BLOCK_ANY $20), $24 blocks (pt RichterColumnsBlocked pt:713), $80/$81 floor and slope (FloorCheck pt:851).
* Probe geometry constants (pt enum, pt:17-29): five floor columns read `COLUMNS_BELOW_FEET=$16` below position; waist read `$0B`; low blocked columns `$12`; solid-under check `$0E`; feet `$1E`; wall probe 6 points (first column 0 standing, 3 crouching, 5 in air/fall); ladder look-down starts `$18` below, steps 8, lowest Y `$B0`.

## 4. Calls out of Richter's files to code that is NOT in them
(file:line = first use in the 13 files; defining record file = where its `@routine` lives). Counts are lines containing the call in the 13 files.

### 4.1 Object system / kernel (banks $43-$47, always resident)
| name | what for | used at (count) | defined in |
|---|---|---|---|
| ClearObject (0046:1ED) | empty a slot (whip, crash objects, slots 1-15 on death/leap) | rf:55, rh:39,236, ro many (65) | object/lifecycle.c:39 |
| ClearObjectInY (0046:1E7) | empty a second slot (companion copy) | ro:3886, pl:658 (2) | object/lifecycle.c:68 |
| ApplyVelocityX / ApplyVelocityY | move an object by its velocity (RichterObjectApplyVelocity, A01E) | ro:1345,4537 / ro:1343,4535 | object/motion.c:84 / :104 |
| NegateVelocityX / NegateVelocityY | turn velocity round when facing left / bounces | ro:1394,5773, pl:541 / ro:6204 | object/motion.c:165 / :183 |
| AngleFromDelta, ScaleByCosine, ScaleBySine, SetVelocityFromAngle | aimed/circling objects (kinds 6, $0B, $0C, $10, $12, $14) | ro:4609,5949 / 6439 / 6456 / 4689,4836,5723 | math/trig.c:315 / :162 / :139 / :188 |
| LoadObjectRecord (0047:0E6) | stage-overlay copies in pl load an object's record | pl:759,946 | object/spawn.c:8 |
| RecordObjectEvent (0046:319) | mark an event the save remembers | pl:763 | system/progress.c:206 |
| SoundCommand (0043:393) | sound effects: whip $03, hurt $65, death $60, life lost $64, $62/$63/$4A/$12/$24/$23/$31/$32/... | rf:48,762,914... (19) | audio/sound_calls.c:140 |
| StartListChannelKind2 (0045:51F) | start a sound list on a channel: channel 7 = player animation sound, channel 6 = crash / leap lists | rs:1199, pi:829,1140,1169 (7) | system/channels.c:114 |
| StartScriptSlotKind1 (0045:52E) | start a (palette/effect) script in a slot: slot 7 = hit scripts (RichterStartHitScript rs:1753), slot 6 = crash scripts | rs:1753, pi:836,1143,1175 (5) | system/channels.c:203 |
| StartSoleScriptSlot (0045:552) | script start for kinds $0B/$0E/$12 | ro:4730,5414,5999 (3) | system/channels.c:349 |
| FadeAndStopSound (0045:587) | music out on death (via abi shim rs:1305) | rs:1297-1305 | system/game_mode.c:1789 |
| RichterStartDebrisBurst (01BA:6D0) | debris puff at a marked column (RichterDebrisOnMarkedColumns rf:22) | rf:73 | object/debris_burst.c:74 (a Richter routine in another file) |
| SelectVramReadAddress / SelectVramData | tile-attribute read from VRAM inside ProbeTileRead9991 | ptp:155,162 | system/video.c:73 / :92 |
| table_jump_shim / run_routine / call_routine / call_original | ABI plumbing (jump through a table to a routine by address) | many | include/machine.h (CPU/stack emulation plumbing, not game logic) |

### 4.2 Stage overlay vectors (bank 6B, $8000, per-stage code)
| vector | what for | used at | defined in |
|---|---|---|---|
| StageTileRead ($8006) | the stage's terrain read at point zTemp00-03 (returns the attribute) | pt:53, ro:2224 (kind 2/?), ro:4020 (RichterObjectProbe) | object/terrain.c:831 (the stage-overlay copy; ptp = the 05C0 group's copy at $9991) |
| StageVecClearBitRows ($8009) | stage's bit rows; death "points" rows (RichterDeathPointStep/Row) and kind $12 end | ro:1796 etc | the per-stage `StageVec8009_*` (e.g. 024D) via I/ram.h:389 |
| TerrainLookup / TerrainLookupAlt (stage-overlay $95AB/$960B or $98BD/$991D) | probe boxes for objects | pb copies | object/terrain.c:1068 / :1089 |
| MapOverlayBanks5And6 ($80A0) / MapOverlayBank7 ($80B7) | map the player program (these ARE in pl:332/360, but live in 024D) | stage_play.c:57 | pl:332,360 |
| PlayerAndCameraFrame, PlayerWall/PlayerFloor/PlayerMoved | the caller side (camera) | camera.c:724; pt:2309-2345 are in-scope dispatchers | object/camera.c |

### 4.3 State owned elsewhere that Richter's files read or write
* HUD / health: zPlayerHealth ($2098, rs:1136,1322,1576-1662) written here; the health bar follows it in `StepStageFrame` (system/stage_tick.c:395). zField94 (hearts BCD $2094): read pi:704,818,955,1104,1183, written pi:840,1107,1612 and rs:1117; HUD blend in StepStageFrame (the "shown byte zField94" blend). zField93 (item): rs:1116, pi, ro. **No score is touched by these files** (grep "score" = no hits); score is in the enemies' hit code.
* Camera/scroll: CameraMode ($3EB6) pt:1586,1590 (ladder check), CAMERA_PUSH_IGNORED = $18 (rs:808), mode $17 holds still (ro:1364, Maria); ScrollSpeedX/Y ($3E9E/$3EA6) ro:1310,1318,4557; SCROLL->x_lo/x_hi/y_lo/y_hi (ptp tile read); zPlayerPush ($20C9) bits: 0 on floor, 4/5 add to speed, 3 lifts scroll, 1/2 force wall (camera.c:724; rs:808; pt:422); zPlayerPushDepth ($20CB) pt:342; zFieldCA ($20CA) rs:545.
* Time/fade/mode: zWaveCounter $208B (28 uses: object timing), zFrameTick $2032 (24 uses), TimeSlowMode $3BD8 (rs:4643; kinds 6/$10), zFadeCount $209B and zFadeActive $203C (kind 6 ro:3594, $10, fade 2 at end), zSubStep $2038 (rs: set 4/5; ro death; stage dispatches), zField89 $2089 (death end ro:2096), zField82/83/85/8C/8E (pl:391, ps), zRasterStage + PlayerKeptRasterStage $3BEA (kind $0E ro:5388), zGameRunning (pss), zRamBaseBank $20DB (pl:332,360), zRichterObject $20D9.
* Hit tests: slot 0 receives OBJ_HIT_TAKEN/OBJ_HEALTH from `HitTestAllObjects` (object/hit_test.c:469, `HitTestObject` :340) and the whip's OBJ_HIT_BY_SLOT (RichterWhipStrike ro:2549). The stage's report (StageHitReport $3BEB-$3BEE) read by RichterWhipSpark (ro:2503) and written by `ReportHitToStage` (pl:997: copies the stream count and slot 3's hitbox X/Y).
* Stage-owned drop/enemy data read by Richter's objects: slots $10-$57 (`RichterFindTarget` ro:5597 scans for OBJ_HITBOX_ON==2 and health bit 7), OBJ_HITBOX_ON of the hitter, `ObjectTouchesPlayerBox` (ps:275).

## 5. Copies, near-copies, and dead code

### 5.1 Maria copies colocated in these files (every one has a `Maria*` twin in the same file; bodies are shared via a "layout" struct, so the C is already one body)
| file | Maria routines | notes |
|---|---|---|
| rs | 14: MariaApplyMoveAndPush rs:652, MariaClearWork 1022, MariaClearKeepPlace 1084, MariaStartHitScript 1787, MariaStepIndex 2255, MariaOnMarkedFloor 4736, MariaFallGravity 4816 (pull $24 not $38), MariaInvincibleTick 5019, MariaPadForcesOff 5046, MariaTurnOnPress 5079, MariaAirTurn 5131, Maria vector stubs 679-705 | those at 01DD/01DE/01E0 sectors, same $A000-bank addresses |
| ro | 23: MariaObject* (MarkOn, Take2FE8, FromPlayer, Slot, NextState, AtPlayer, AddXLow/High, AnimationList...) | e.g. ro:72, 141, 245, 290 |
| pi | 15: MariaClearPadOverrides, AnimationPoint, AnimationWait/Running/Tick/SetAnimation, CheckTurnWindow, NoteItemPress, CheckItemHearts, TryItemCrash (slots 3-14 not 3-15), + Maria-only ReadPad/PadSequence/UseItem | tables offset +$322/+$327/+$4FD |
| pt | 29 | tables offset +$31C; Maria has 3 columns not 2 for blocked/ledge |
| pl | 3 | MariaStateDoubled 277, MariaSetVelocityY/XFromTable 458/507 |
Maria-only (no Richter twin, out of scope): pi:1386-1684, pt:2418-2498 (marked-column probes), ro:1242-1570 etc.

### 5.2 Richter-internal near-copies (candidates to merge natively)
* Player vs object animation engine: `RichterAnimationPoint/Wait/Running/Tick/SetAnimation` (pi:130,249,291,329,412; slot 0, fields OBJ_ANIMATION/OBJ_ANIMATION_AT/OBJ_HURT_TIMER/OBJ_FRAME, list table $BC1B) vs `RichterObjectAnimationList/SetAnimation/Tick/Running/Wait` (ro:920,1039,1065,1112,1143; X = slot, table $DA99, same algorithm). One C body with a (slot, table) pair covers both (pi:194 already has an `AnimationLayout` struct; ro:989 same for objects).
* Pairs differing only by table/facing: RichterSpeedWalk/Jump/Backstep (rs:2616/2635/2653), RichterLedgeHurtA/B (rs:2907/2943), RichterNudgeA/B (rs:3013/3032), RichterUpWhipLeft/Right (rs:3125/3177), RichterClimbLowStep0/HighStep0 (rc:346/389), RichterClimbLow/High state handlers (rc:640/653, same `climb_step`), RichterReactFillD/B (rs:3321/3340), RichterReactE/10/11/12/13 (rs:3400-3482), RichterOnMarkedFloor vs RichterOnMarkedUnderFeet (rs:4680 / rf:185), RichterStandStep2 vs ...Timer (rs:2065/2094), RichterHurtLandOnMarked vs ...Feet (rh:1119/1142), RichterLandOnMarked vs ...Feet (rf:823/803), RichterHurtKindThree vs KindFour (rh:666/706), RichterObjectFall / FallSlow / Fall38 / FallCapped (ro:707,725,3533,2754), RichterObjectMarkOn/Off/Stop*/AddX*, RichterKind5 and Kind12 flights (ro:3437), RichterKind4 and Kind10 (flames) burning (ro:4346, 4501).
* `RichterObjectSlot` (ro:221, kind 0) = `RichterObjectSlotLast` (ro:6513, kind $15 handler: "the same bytes at this address"): both are empty handlers. `RichterClaimKind3Slot` (ro:3956) is `MariaClaimKind3Slot` "in Richter's overlay, the same bytes".
* Stage-overlay copies in the player files (same code, per-overlay constants):
  - `ProbeBoxes05C0/0720/0880/09E0/0B40/0CA0/0E00/0F60/10C0/12D0/13F0/16C0/18D0` and their `ProbeBoxesFlagged*` twins (pb: 26 routines, 13 overlays x2; run 6B:98BD / 6B:991D): identical instructions to `TerrainLookup`/`TerrainLookupAlt` of the 024F group (object/terrain.c:1068/1089), differing only in the probe-table address (list in section 3.3); they share `terrain_lookup_columns` / `terrain_lookup_alt_columns`. Native: ONE function plus a table pointer per stage.
  - `ResetStageVariables024D..18CD` (pss: 23 routines, run 6B:80CB): identical except the $207E pointer value; pointer per overlay: 024D $C20D, 050D $CE66, 05BD $BE15, 071D $C24E, 07CD $DC50, 087D $C3AA, 092D $DB8F, 09DD $C274, 0A8D $DDD7, 0B3D $D46F, 0BED $DA06, 0C9D $C31A, 0D4D $D937, 0DFD $C15C, 0EAD $B389, 0F5D $B1F3, 100D $D556, 10BD $C58C, 116D $DB63, 12CD $D25A, 160D $D916, 16BD $BF26, 18CD $C373 (one shared `reset_stage_variables(lo,hi)` body pss:20). Native: one function + table of 23 demo-record pointers.
  - `ProbeTileRead9991` (ptp:1 routine, 05C0:191): "every overlay that holds it holds the same bytes and the same table, so one routine serves them all" (ptp:7). Same logic as `TerrainTileRead` at $967F of the other overlay group.
  - `TileNudgeAt9C82`, `TileLift7At9C87`..`TileLift1At9CC3` (pl:83-218), `TileHalfStepAAt9A93`, `TileHalfStepBAt9AA7` (pl:858,876): tile handlers (attribute $80-$9B) of overlay 10C0 (the 05BF group holds the same bytes); `TileLiftNAt...` are one routine with N = 7..1 (`tile_row_up(amount)` pl:34).
  - `EmptyHandler823B` (024D) / `EmptyHandler9CFC` (0720): empty `RTS` handlers (pl:49,66).
  - `StepStageTable9C20` (050D, pl:391), `LoadRecordThenRecordEvent` (09EB, pl:744), `LoadRecordThenFrameByKind` (0720, pl:932), `StoreHitFromTable`/`ReportHitToStage` (0E00, pl:969,997), `ReportHitUnlessTwo`/`HitKindFromBit1` (0720, pl:1026,1064), `HitKindFromBit7` (05C0, pl:1089): single-overlay or small-group stage handlers that happen to live in this file (these are NOT Richter code).
  - `WaitForField85Two`, `StepFlashTimer`, `NextStateByKindBits`, `StepFlashTimerDown` (ps:51-219, overlay 0720 and "seven overlay copies"): a stage's flash object, not Richter.
* "Same code in other stage overlays" via `resident_at(...)`: `abi_RichterApplyMoveAndPushGoTo` (rs:652), `PlayerWall/PlayerFloor/PlayerMoved` (pt:2309-2345) pick Richter or Maria by which sector is resident at $A021/$A024/$A006.

### 5.3 Unreachable / dead / untraced
* `RichterOrphanClearWhipAir` (rs:2003): "Nothing reached calls it"; zero callers anywhere in the record (only its abi wrapper).
* `RichterDownOnFirstColumnFloor` (rf:430): "Nothing is known to reach it"; only its abi wrapper (rf:1351).
* `RichterReadColumnsHigh` (pt:637): only its abi wrapper in the record; no C caller (the $0B-below waist read).
* `RichterObjectSlotLast` (ro:6513) and `EmptyHandler*`: reachable only as table entries, they do nothing.
* Untraced (no script exercised them; the C is written from the disc bytes): row above the map in `RichterReadAbove` (pt:124); `MoveObjectUpBySigned` negative arm (pl:899), `HitKindFromBit7` kind-2 arm (pl:1094), `NextStateByKindBits` nibbles 6-11 (ps:157), flash end (ps:95), 12 of 23 `ResetStageVariables` have untraced stores (pss:6-7). Maria-only untraced items (pi:893,1421,1488,1532,1557, pt:218,1048,1964,2010,2055,2423-2477, ro:1246-1574, rs:4820,5136) are out of scope.
* Leftovers: the `RH_*` address enum (rs:18-33) and `PlayerDoorReady` etc are scaffolding; `richter_exits.c` has NO routine of the original (rx:1-9): it is the C's own register-exit log (rl_* functions), pure ceremony.

## 6. Routines that WAIT
Every `WAITS:` header in the 13 files says `no.` (counts: rs 104, rc 13, rf 22, rh 29, ro 170, pi 37, pt 56, pl 36, ps 6, pb 26, ptp 1, pss 23 - all "no"). The record therefore has NO routine marked as a real wait/yield. But the code has a **frame-wait idiom** that the header does not mark:
* `RichterAnimationWait` (pi:249, 01BB:659) and `RichterObjectAnimationWait` (ro:1143, 01C0:240): step the animation; if it has NOT ended they pop the caller's return address (two `pull8`) so the caller's remaining work is skipped this frame and the caller's caller returns ("the caller's own work waits for the end"). Equivalent in a native port: `if (!animation_ended) return;`.
  Callers (all "returns past this routine while it runs"): RichterStandStep1 rs:1941 (attack stand), crouch steps through helper `check_animation_ended` rs:4130 (RichterCrouchStep1/3/4), RichterAirStep1/2 and RichterFallAttacking via helper `wait_dropped` rf:116, RichterStateLandCrouch rf:565, RichterHurtThrownLanded rh:935,954, RichterClimbStep1 rc:443, RichterAirStep... and, for objects: death pieces `RichterDeathPieceFly` ro:2047, kind 6 steps (ro:3676,3733,3795), kind 9 (ro:3278), kind 4 splash... (shared wrapper `object_wait` ro:1700).
* Other timing is by counters, not waits: OBJ_HURT_TIMER (animation frame), OBJ_LOOP_FLAGS (crash timer $60), OBJ_ANIM_TIMER (hit timer), PlayerDyingTimer ($60), PlayerInvincibleTimer, zFieldC4 (climb turn-back count 7), OBJ_FALL_DRIFT_DELAY (4), `CountDownThenStand` (pl:563). `RichterDyingStep` (rs:1235) is a poll-per-frame wait on PlayerDyingTimer.
* `StageSubStepPlay`'s own WAITS header: "where its callees wait" (stage_play.c:84,112 for StagePlayerFrame/Objects: "where the player's frame waits"). No other stack-wait.

## 7. Size per file and ceremony versus logic
Line counts from `wc -l`; routine counts = `@routine` tags. "ceremony" is a coarse awk measure (abi_* and *_shim function bodies + `jsr_push/jsr_pop` + `cpu.`/`abi_flag`/`abi_nz`/`*_shim(` call lines + typedef/enum/struct declarations); "other" is everything left, which still includes struct-field filling of exit records and `rl_*` logging calls, so true logic is smaller than "other".
| file | lines | routines | comment lines | abi/shim fn lines | jsr/shim/cpu lines | type decl lines | other (logic-ish) |
|---|---|---|---|---|---|---|---|
| richter_state.c | 5190 | 104 | 1051 | 1449 | 298 | 211 | 1793 (~35%) |
| richter_climb.c | 692 | 13 | 154 | 12 | 46 | 48 | 383 (~55%) |
| richter_fall.c | 1373 | 22 | 257 | 39 | 115 | 91 | 788 (~57%) |
| richter_hurt.c | 1302 | 29 | 313 | 97 | 104 | 64 | 635 (~49%) |
| richter_objects.c | 6665 | 170 | 1691 | 355 | 1048 | 346 | 2767 (~42%) |
| richter_exits.c | 293 | 0 | 7 | 0 | 58 | 47 | 158 (all register-exit log helpers; no original routine) |
| player_input.c | 1684 | 37 (15 Maria) | 386 | 333 | 35 | 64 | 700 (~42%) |
| player_terrain.c | 2498 | 56 (29 Maria) | 564 | 587 | 82 | 74 | 946 (~38%) |
| player_leaves.c | 1129 | 36 (stage handlers) | 331 | 242 | 17 | 44 | 361 (~32%) |
| player_states.c | 403 | 6 (stage flash) | 65 | 48 | 9 | 37 | 211 (~52%) |
| player_probe_boxes.c | 524 | 26 | 259 | 104 | 0 | 0 | 109 (all 26 are 1-line calls; real logic = 2 shared bodies elsewhere) |
| player_tile_probe.c | 210 | 1 | 21 | 4 | 22 | 24 | 130 |
| player_stage_start.c | 461 | 23 | 198 | 96 | 0 | 2 | 116 (one 20-line body shared by 23) |
Totals: 24 914 lines in the 13 files (+ I/player_objects.h 94, I/ram.h 1157, I/ramtypes.h 1239, I/richter.h 708 with 33 typedef struct/enum of "exit records" for the registers). 523 routine tags in the 13 files; ~260 of these are Richter code proper (rs 104 incl. 14 Maria and 13 vector stubs; rc 13; rf 22; rh 29; ro 170 incl. 23 Maria; pi 22 Richter; pt 27 Richter), ~75 are Maria twins, ~56 are stage-overlay routines parked in these files (pl 36 less 3, ps 6, pb 26, ptp 1, pss 23 = 92 incl. copies).
Ceremony kinds: (a) `abi_*` wrappers that load `cpu.a/x/y` and `abi_nz/abi_flag` to reproduce 6502 registers/flags for callers still in assembly; (b) `*_exit_shim` functions that replay exit state; (c) `jsr_push(0x....)`/`jsr_pop()` pairs that fake the return-address stack so `RichterAnimationWait`'s double-pull and `resident_at` dispatch work; (d) `RegLog`/`rl_*` (richter_exits.c) logs; (e) `switch(handler)` over $A27E/$ABC3/$AF5A/... table words that re-dispatch to C functions (rs:1459, rc:600, rf:1295, rh:1271, ro:2425); (f) typedef'd exit records (`StandStep`, `WalkStep`, `CrouchStep`, `AttackStand` in rs:166-300 are mostly logs of which checks ran, for replaying flags). Real logic is: pad read, state tables, ground probes, speeds, the per-state transitions, the 20 object kinds, hit gate.
Rough "native" size: Richter proper is about 100 real routines (state handlers ~45, helpers ~35, hit/death ~20) and ~20 object kinds of 3-8 small state handlers each (about 150 tiny routines in ro, mostly 15-40 real lines).
