/*
 * maria_air.h: Maria in the air and on a ledge, her attack and item crash, and item 4's state (maria_air.c, maria_climb.c,
 * maria_attack.c, maria_item4.c). The twin of player_air.h, with her own numbers, tables and routines.
 *
 * What these files call that other areas of player/ own is declared at the end, under "wanted": each is named as the record
 * names it (MariaStand -> maria_stand); the owner's header must agree.
 */
#ifndef RONDO_MARIA_AIR_H
#define RONDO_MARIA_AIR_H

#include <stdbool.h>
#include <stdint.h>

#include "system/state.h"

/* Item 4's use of her object's work_d (the record's OBJ_FLASH_FRAMES): the rows of its tiles copied so far (0 to $20). It is
   cleared when the item is thrown (maria_throw_item) and counts in maria_item4_copy_tiles. */
#define ITEM4_TILES_DONE(o) ((o)->work_d)

/* ---- the air: the jump, the fall, the landings (maria_air.c) ---- */
/* @routine 01DE:26A MariaStateJump: states 3, 11 and 12, in the air. */
void maria_state_jump(void);
/* @routine 01DE:4A0 MariaStateFall: state 4, the fall. */
void maria_state_fall(void);
/* @routine 01DE:41F MariaStateLanded: state $0A, after a hard landing. */
void maria_state_landed(void);
/* @routine 01DE:1F0 MariaGravityLight: light gravity ($0030 a frame), held at $07xx. */
void maria_gravity_light(void);
/* @routine 01DE:440 MariaJumpGravity: the jump's gravity, but for the hover. */
void maria_jump_gravity(void);
/* @routine 01DE:457 MariaSecondJump: her second jump in the air. */
void maria_second_jump(void);
/* @routine 01DE:241 MariaFeetOnMarkedFloor: whether her feet land on a marked floor; *row is the row of the tile the read
   met (the record's zTemp02), for maria_land_on_marked_feet. */
bool maria_feet_on_marked_floor(uint8_t *row);
/* @routine 01DE:2B8 MariaJumpLand: lands her on the floor found at `column`. */
void maria_jump_land(uint8_t column);
/* @routine 01DE:305 MariaLandOnMarked: lands on a marked floor, then onto the ledge's hold. */
void maria_land_on_marked(void);
/* @routine 01DE:2F7 MariaLandOnMarkedFeet: lands on the mark under her feet; `row` from maria_feet_on_marked_floor. */
void maria_land_on_marked_feet(uint8_t row);
/* @routine 01DE:38D MariaLandOnMarkedBack: the landing on a mark when nothing is 8 across: the hold behind her or ahead. */
void maria_land_on_marked_back(void);
/* @routine 01DE:36B MariaLedgePose: gives her the hold on a ledge for a pose. */
void maria_ledge_pose(uint8_t pose);
/* @routine 01DE:37E MariaLedgeHoldAt: puts her Y at the ledge's, her animation stopped, step 0; returns her facing. */
uint8_t maria_ledge_hold_at(uint8_t y_lo);
/* @routine 01DE:3E2 MariaLedgeFloorBelow: the read $16 below her at her X; its bit 2 (0 or 4). */
uint8_t maria_ledge_floor_below(void);

/* ---- the ledge: states 5 to 8 (maria_climb.c) ---- */
/* @routine 01DE:51A MariaStateClimbLow: states 5 and 6. */
void maria_state_climb_low(void);
/* @routine 01DE:73A MariaStateClimbHigh: states 7 and 8. */
void maria_state_climb_high(void);
/* @routine 01DE:52C MariaClimbMove: stopped, but for the step's speed when her animation moves on. */
void maria_climb_move(void);
/* @routine 01DE:563 MariaClimbPad: the pad on a ledge's hold. */
void maria_climb_pad(void);
/* @routine 01DE:608 MariaClimbLowFrame: step 0 of the hold ahead. */
void maria_climb_low_frame(void);
/* @routine 01DE:74C MariaClimbHighFrame: step 0 of the hold behind. */
void maria_climb_high_frame(void);
/* @routine 01DE:666 MariaClimbAttack: her attack from a ledge. */
void maria_climb_attack(void);
/* @routine 01DE:671 MariaClimbWait: a step that waits on her animation, then back in the hold. */
void maria_climb_wait(void);
/* @routine 01DE:677 MariaClimbAcross: step 2, across to the ledge's edge. */
void maria_climb_across(void);
/* @routine 01DE:6E2 MariaClimbTurn: step 3 of the hold ahead. */
void maria_climb_turn(void);
/* @routine 01DE:731 MariaClimbUp: step 4, up onto the ledge. */
void maria_climb_up(void);
/* @routine 01DE:79B MariaClimbLetGo: lets go of the ledge: a jump, or a drop down a ladder. */
void maria_climb_let_go(void);
/* @routine 01E0:2C7 MariaReadAtOffset: the terrain read at her place plus the pair at `offset` of the probe offsets; its answer. */
uint8_t maria_read_at_offset(unsigned offset);
/* @routine 01E0:37A MariaJumpOrClimb: the jump pressed; with down held, only when a ladder is below. */
bool maria_jump_or_climb(void);
/* @routine 01E0:414 MariaNotePressesB: keeps this frame's presses of buttons II and I in g.forced_press_b. */
void maria_note_presses_b(void);
/* @routine 01E0:424 MariaOrForcedPressB: adds `bits` to g.forced_press_b; the new value. */
uint8_t maria_or_forced_press_b(uint8_t bits);
/* @routine 01E0:42B MariaItemOrAttack: the attack button, or with II held and the item direction pressed, the item's throw. */
bool maria_item_or_attack(void);

/* ---- the attack, the item crash, the jump's start (maria_attack.c) ---- */
/* @routine 01DD:366 MariaCrashInAir: starts her item crash in the air. */
void maria_crash_in_air(void);
/* @routine 01DD:36F MariaCrashOnGround: starts her item crash from the ground. */
void maria_crash_on_ground(void);
/* @routine 01DD:3C0 MariaSequenceMoveStart: starts the move of her pad sequence (state $11). */
bool maria_sequence_move_start(void);
/* @routine 01DD:3E4 MariaAttack: does what the attack button said (g.attack_kind). True is the record's Z: the attack's
   object went (or the throw left the standing attack to follow); false when both attack slots were out, or the throw ended
   the frame itself. */
bool maria_attack(void);
/* @routine 01DD:3EB MariaAttackSlot: starts her attack's object in slot 3 or 4; true when it did. *slot the slot looked at last. */
bool maria_attack_slot(uint8_t *slot);
/* @routine 01DD:40D MariaAttackFromUse: the attack button's press as maria_use_item left it. */
void maria_attack_from_use(void);
/* @routine 01DD:41B MariaStandAttack: the standing attack (state 0, step 1, animation $20). */
void maria_stand_attack(void);
/* @routine 01DD:42B MariaAttackAndThrow: the standing attack, then the item thrown. */
void maria_attack_and_throw(void);
/* @routine 01DD:42D MariaThrowItem: throws the item in hand. True is the record's Z (as maria_attack says). */
bool maria_throw_item(void);
/* @routine 01DD:4E7 MariaCrashFrame: a frame of her item crash (state 0 step 2, or step 5 of a ledge's states). */
void maria_crash_frame(void);
/* @routine 01DD:507 MariaCrashEnd: the crash frame of kinds 4 and 5. */
void maria_crash_end(void);
/* @routine 01DD:522 MariaCrashRecover: the end of a crash for her: the item's first use to come again, no hit timer. */
void maria_crash_recover(void);
/* @routine 01DD:530 MariaCrashTurn: the crash frame of kind 6. */
void maria_crash_turn(void);
/* @routine 01DD:54C MariaCrashPhase: the crash frame of kind 1. */
void maria_crash_phase(void);
/* @routine 01DD:559 MariaCrashWait: a crash's first phase. */
void maria_crash_wait(void);
/* @routine 01DD:56B MariaCrashSignal: a crash's phase that waits on g.crash_field_d2. */
void maria_crash_signal(void);
/* @routine 01DD:58B MariaCrashRise: a crash's last phase. */
void maria_crash_rise(void);
/* @routine 01DD:5AD MariaCrashFall: the crash frame of kinds 2 and 3. */
void maria_crash_fall(void);
/* @routine 01DD:5C0 MariaCrashPhaseB: the crash frame of kind 0. */
void maria_crash_phase_b(void);
/* @routine 01DD:5CD MariaCrashLand: phase 1 of crash kind 0. */
void maria_crash_land(void);
/* @routine 01DD:6AD MariaSetAnimationZero: animation 0. */
void maria_set_animation_zero(void);
/* @routine 01DD:6B2 MariaSpeedWalk: the walking speed by her facing. */
void maria_speed_walk(void);
/* @routine 01DD:6C8 MariaJump: starts her jump (state 3, step 0). */
void maria_jump(void);
/* @routine 01DD:70A MariaJumpSpeed: the jump's rise. */
void maria_jump_speed(void);
/* @routine 01DD:729 MariaLiftThree: up three rows, no higher than the top of the map. */
void maria_lift_three(void);
/* @routine 01DE:707 MariaClimbHold: back in her ledge's hold (states 5 to 8). */
void maria_climb_hold(void);

/* ---- item 4 and the pad sequence's move (maria_item4.c) ---- */
/* @routine 01DF:6AE MariaStateItem4: state $10. */
void maria_state_item4(void);
/* @routine 01E0:0EA MariaStateSequence: state $11. */
void maria_state_sequence(void);
/* @routine 01DF:6BD MariaItem4Start: step 0. */
void maria_item4_start(void);
/* @routine 01DF:6EC MariaItem4Landed: item 4 on the ground. */
void maria_item4_landed(void);
/* @routine 01DF:6FA MariaItem4CopyTiles: four words of item 4's tiles in video memory; true when all are done. */
bool maria_item4_copy_tiles(void);
/* @routine 01DF:728 MariaCopyVramWord: one video memory word copied from `from` to `to`. */
void maria_copy_vram_word(uint16_t from, uint16_t to);
/* @routine 01DF:752 MariaItem4Jump: item 4's jump. */
void maria_item4_jump(void);
/* @routine 01DF:75F MariaItem4ToAir: item 4 in the air. */
void maria_item4_to_air(void);
/* @routine 01DF:76B MariaItem4Walk: step 1, the walk. */
void maria_item4_walk(void);
/* @routine 01DF:7FA MariaItem4Still: item 4 standing still. */
void maria_item4_still(void);
/* @routine 01E0:00D MariaItem4Blocked: true when the way ahead is open. */
bool maria_item4_blocked(void);
/* @routine 01E0:031 MariaItem4Air: step 2, in the air. */
void maria_item4_air(void);
/* @routine 01E0:0C6 MariaItem4End: ends item 4. */
void maria_item4_end(void);
/* @routine 01E0:0DA MariaItem4Cancel: button II pressed with the item direction held. */
bool maria_item4_cancel(void);

/* ---- wanted from the other areas of Maria (each declared by its owner too; the prototypes agree) ---- */
/* A (maria_frame.c, maria_stand.c, maria_ground.c) */
void maria_stand(void);                         /* MariaStand: state 0, step 0, standing */
void maria_to_fall(void);                       /* MariaToFall: state 4, her fall begun */
void maria_stop_moving(void);                   /* MariaStopMoving: no speed along Y and X */
void maria_stop_x(void);                        /* MariaStopX: no speed along X (the record's MariaStopX of maria_frame.c) */
void maria_clear_slot5_as_kind9(void);          /* MariaClearSlot5AsKind9: slot 5 emptied as kind 9 (item 4's end) */
void maria_replace_slots_one_two_kind5(void);   /* MariaReplaceSlotsOneTwoKind5 */
void maria_check_bit3_under(void);              /* MariaCheckBit3Under: the burst when a column under her reads bit 3 */
/* E1 (richter_state.c's Maria twins) */
void maria_pad_forces_off(void);                /* MariaPadForcesOff */
void maria_air_turn(void);                      /* MariaAirTurn */
bool maria_on_marked_floor(void);               /* MariaOnMarkedFloor: the floor under her is marked */
void maria_start_hit_script(uint8_t script);    /* MariaStartHitScript */
/* E1 (player_input.c's Maria code, maria_input.h): maria_animation_set / _tick / _wait / _ended_after_tick,
   maria_note_item_press, maria_try_item_crash, maria_use_item, maria_use_item_from_throw, maria_clear_pad_overrides.
   E2 (maria_e2.h): maria_read_columns, maria_floor_check, maria_solid_under_column, maria_has_no_footing, maria_land_on_floor,
   maria_lift_by_column, maria_marked_above, maria_read_below / _on_screen / _under_feet, maria_column_offset, maria_jump_pressed,
   maria_ladder_check, maria_claim_slots_b. The kernel's walls (player_camera_internal.h): player_wall_left, player_wall_right. */

#endif
