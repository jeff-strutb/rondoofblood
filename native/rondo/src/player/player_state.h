/*
 * player_state.h: Richter's frame, his start and death, and his standing, walking and crouching states, with the changes of
 * state they and the other states make (stand, fall, jump, knock-back, hurt jump, climb start, item crash end).
 *
 * Files: player_state.c (the frame, the hit gate, invincibility, the dying), player_start.c (start, the death's leap, the move
 * and push after the camera), player_stand.c (stand, walk and crouch states, attacks), player_moves.c (the changes of state and
 * the speeds). Every routine here is Richter's: Maria's twins are stage 7.
 */
#ifndef RONDO_PLAYER_STATE_H
#define RONDO_PLAYER_STATE_H

#include <stdbool.h>
#include <stdint.h>

#include "player/player_air.h"
#include "player/player_hurt.h"
#include "player/player_terrain.h"
#include "system/state.h"

/* The state and the step to go with it (the record's pair of stores to the object's state and substate). */
static inline void player_set_state(uint8_t state, uint8_t step)
{
    g.objects[0].state = state;
    g.objects[0].substate = step;
}

/* ---- what the entry points of the stage call (player.h declares player_frame) ---- */

/* @routine 01B9:10F RichterStart: starts Richter as g.stage_start says (0 a new run, 1 the health, 2 the stand, 3 the clear). */
void player_start(void);
/* @routine 01BD:023 RichterLeapClearingOthers: the death's leap. */
void player_leap_clearing_others(void);
/* @routine 01BE:61D RichterClearOthersKeepWhip: every object but him cleared, and the whip when it is kept. */
void player_clear_others_keep_whip(void);
/* @routine 01B9:16F RichterAnimationSound: the sound list of the frame on show. */
void player_animation_sound(void);
/* @routine 01B9:02A RichterApplyMoveAndPush (and the jump at 01B9:027): after the camera's move, the columns and the lift a push gives. */
void player_apply_move_and_push(void);

/* The state handlers this area owns, which the frame's dispatch calls. */
/* @routine 01B9:3D6 RichterStateStand: state 0, standing: the step's handler (still, attacking, item crash). */
void player_state_stand(void);
/* @routine 01B9:739 RichterStateWalk: state 1, walking. */
void player_state_walk(void);
/* @routine 01B9:85E RichterStateCrouch: state 2, crouching: the step's handler. */
void player_state_crouch(void);

/* ---- what the other areas of Richter call (air, climb, hurt, objects) ---- */

/* Changes of state. */
/* @routine 01B9:7AC RichterStand: state 0, step 0, animation 1, no speed. */
void player_stand(void);
/* @routine 01B9:521 RichterToFall: state 4, animation $10, Y speed 3, no X speed. */
void player_to_fall(void);
/* @routine 01B9:6C5 RichterToAir: takes to the air (state 3 step 0, the jump's speed, animation by the pad). */
void player_to_air(void);
/* @routine 01B9:683 RichterKnockBack: knocked into the air (state 3, animation $31). */
void player_knock_back(void);
/* @routine 01B9:5F2 RichterToHurtAir: the hurt jump (state 3, step 2) with the item's reaction; item 5 goes to the item crash. */
void player_to_hurt_air(void);
/* @routine 01B9:644 RichterItemCrashFive: item 5's crash, from a hurt jump (state 0, step 2). */
void player_item_crash_five(void);
/* @routine 01B9:54B RichterLedgeHurtA, 01B9:55A RichterLedgeHurtB: a hurt jump off a ledge, or item 5's crash there. */
void player_ledge_hurt_a(void);
void player_ledge_hurt_b(void);
/* @routine 01B9:580 RichterUpWhipLeft, 01B9:5C8 RichterUpWhipRight: off a ledge up into the air, or onto a ladder falling. */
void player_up_whip_left(void);
void player_up_whip_right(void);
/* @routine 01B9:5C4 RichterNudgeBJump: the second nudge and the jump up off the ledge. */
void player_nudge_b_jump(void);
/* @routine 01B9:5AB RichterNudgeA, 01B9:5BC RichterNudgeB: moves him off a ledge by the first or second table, by facing. */
void player_nudge_a(void);
void player_nudge_b(void);
/* @routine 01B9:4AE RichterCrouch: state 2, step 3, animation $0C, no speed. */
void player_crouch(void);
/* @routine 01B9:442 RichterStartWalk: walks the way the pad says (facing 0 right, 1 left), unless button I is held. */
void player_start_walk(uint8_t facing);
/* @routine 01B9:4CD RichterAttack: an attack standing (state 0, step 1). */
void player_attack(void);
/* @routine 01B9:4E4 RichterAttackWithAnimation: an attack from its animation on: step 1, then the whip or the item's object. */
void player_attack_with_animation(uint8_t animation);
/* @routine 01B9:8B6 RichterCrouchAttack: an attack from the crouch (animation 6, state kept). */
void player_crouch_attack(void);
/* @routine 01B9:7C4 RichterClimbStart: takes hold of the ledge the ledge check found (states 5 to 8, step 2). */
void player_climb_start(const Ledge *ledge);
/* @routine 01BB:180 RichterEndItemCrash: ends an item crash on the climb: the last frame held, the animation stopped, step 0. */
void player_end_item_crash(void);
/* @routine 01BA:73A RichterCrashFrame: the frame an item crash shows, by the pair of crash states and the attack's kind. */
uint8_t player_crash_frame(void);
/* @routine 01BA:62F RichterMoveStopped: moves him along X by `move`, stops his animation, step 0. Returns his facing. */
uint8_t player_move_stopped(uint8_t move);
/* @routine 01B9:2E4 RichterTurnOnPress: turns him to the way just pressed; true when he turned. */
bool player_turn_on_press(void);
/* @routine 01B9:1B6 RichterDeathSound: fades the music out and plays the death's sound. */
void player_death_sound(void);
/* @routine 01B9:34C RichterClearWhip: empties object 3, the whip. */
void player_clear_whip(void);
/* @routine 01B9:371 RichterStandStep2Timer: the item crash's timer step (the climb's crash steps go to it too). */
void player_stand_step2_timer(void);

/* Speeds and motion. */
/* @routine 01B9:46C RichterSpeedWalk, 01B9:47E RichterSpeedJump, 01B9:494 RichterSpeedBackstep: the X speed, by facing. */
void player_speed_walk(void);
void player_speed_jump(void);
void player_speed_backstep(void);
/* @routine 01B9:4C0 RichterStopMoving: no speed along Y and X. (RichterStopX, no speed along X, is player_stop_x of the camera:
   player_camera.h.) */
void player_stop_moving(void);
/* @routine 01B9:70C RichterJumpSpeed: a jump's Y speed, stopped along X, lifted off the floor. */
void player_jump_speed(void);
/* @routine 01B9:71C RichterLiftThree: lifts him three pixels, stopping at the top of the map. */
void player_lift_three(void);
/* @routine 01BA:3CB RichterFallGravity: $38 more Y speed a frame, held at $0700. */
void player_fall_gravity(void);
/* @routine 01BA:389 RichterOnMarkedFloor: whether the floor under him is marked. */
bool player_on_marked_floor(void);
/* @routine 01B9:542 RichterPadOverridesOff: the forced presses off. */
void player_pad_overrides_off(void);

/* The hit's reaction and the scripts (also used by the hurt area). */
/* @routine 01B9:2D7 RichterStartHitScript: starts a script in the player's slot. */
void player_start_hit_script(uint8_t script);

/* ---- wanted from the system (core) ---- */
/* wanted (core, system): FadeAndStopSound 0045:587: the music fades out unless the stage's track goes on, and the sound stops. */
void fade_and_stop_sound(void);

#endif
