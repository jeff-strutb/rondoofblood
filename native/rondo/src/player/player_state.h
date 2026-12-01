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
struct PlayerLedge;
void player_climb_start(const struct PlayerLedge *ledge);
/* @routine 01BB:180 RichterEndItemCrash: ends an item crash on the climb: the last frame held, the animation stopped, step 0. */
void player_end_item_crash(void);
/* @routine 01BA:73A RichterCrashFrame: the frame an item crash shows, by the pair of crash states and the attack's kind. */
uint8_t player_crash_frame(void);
/* @routine 01BA:62F RichterMoveStopped: moves him along X by `move`, stops his animation, step 0. Returns his facing. */
uint8_t player_move_stopped(uint8_t move);
/* @routine 01B9:2E4 RichterTurnOnPress: turns him to the way just pressed; true when he turned. */
bool player_turn_on_press(void);
/* @routine 01B9:34C RichterClearWhip: empties object 3, the whip. */
void player_clear_whip(void);
/* @routine 01B9:371 RichterStandStep2Timer: the item crash's timer step (the climb's crash steps go to it too). */
void player_stand_step2_timer(void);

/* Speeds and motion. */
/* @routine 01B9:46C RichterSpeedWalk, 01B9:47E RichterSpeedJump, 01B9:494 RichterSpeedBackstep: the X speed, by facing. */
void player_speed_walk(void);
void player_speed_jump(void);
void player_speed_backstep(void);
/* @routine 01B9:4C0 RichterStopMoving: no speed along Y and X. @routine 01B9:4C6 RichterStopX: no speed along X. */
void player_stop_moving(void);
void player_stop_x(void);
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

/* ---- states of other areas, which the frame's dispatch calls (the record's names in snake_case) ---- */
/* wanted: player_air.h */
void player_state_air(void);            /* RichterStateAir: states 3, 11, 12 */
void player_state_fall(void);           /* RichterStateFall: state 4 */
void player_state_land_crouch(void);    /* RichterStateLandCrouch: state 10 */
/* wanted: player_climb (air area) */
void player_state_climb_low(void);      /* RichterStateClimbLow: states 5, 6 */
void player_state_climb_high(void);     /* RichterStateClimbHigh: states 7, 8 */
/* wanted: player_hurt.h */
void player_state_hurt(void);           /* RichterStateHurt: state 9 */
/* wanted: player_air.h: the fall of an attack whose floor goes (RichterFallAttacking) */
void player_fall_attacking(void);

/* ---- items (air area, player_items.c) ---- */
/* wanted: player_air.h */
bool player_try_item_crash(void);       /* RichterTryItemCrash: true when the item crash started (hearts paid, sound and script) */
bool player_use_item(void);             /* RichterUseItem: true when an attack is to start (the use press); g.attack_kind says with what */

/* ---- terrain (terrain area, player_terrain.h) ---- */
/* wanted: player_terrain.h */
typedef struct PlayerLedge {
    bool high;                          /* the high ledge (the record's zTemp01 = 1), else the low one (0) */
    uint8_t column;                     /* the column that found it (RichterLedgeCheck's X) */
    uint8_t x;                          /* low ledge only: the pixel across its tile the blocked column's read left in zTemp00 */
} PlayerLedge;
void player_read_columns(void);         /* RichterReadColumns */
bool player_has_no_footing(void);       /* RichterHasNoFooting: true when nothing is under him to stand on */
bool player_floor_check(void);          /* RichterFloorCheck: true when a floor is found (the record's C set) */
void player_land_on_floor(void);        /* RichterLandOnFloor: lifts him onto the floor he has sunk into */
bool player_jump_pressed(void);         /* RichterJumpPressed */
bool player_up_held(void);              /* RichterUpHeld (the crouch's direction) */
bool player_ledge_check(PlayerLedge *ledge);    /* RichterLedgeCheck: true at a ledge to act on, filled in */
bool player_ladder_check(void);         /* RichterLadderCheck: true when a ladder is found */
uint8_t player_column_offset(unsigned column);  /* RichterColumnOffset: how far across a probe's column lies, by his facing */
/* RichterReadBelow(row, carry): the terrain attribute at (x, row) on the first screen down; `past` (the row's add carried)
   reads nothing, 0. */
uint8_t player_read_below(uint8_t x, uint8_t row, bool past);
/* RichterReadAbove(row, on_the_map): as above for a row that may lie above the map: `on_the_map` false (the add did not carry)
   reads nothing, 0. */
uint8_t player_read_above(uint8_t x, uint8_t row, bool on_the_map);
void player_lift_by_column(uint8_t column);     /* RichterLiftByColumn */

/* ---- others ---- */
/* wanted: object/object.h */
void object_clear(unsigned slot);       /* ClearObject */
/* wanted: system (FadeAndStopSound 0045:587): the music fades out unless the stage's track goes on, and the sound stops. */
void fade_and_stop_sound(void);

#endif
