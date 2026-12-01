/*
 * player_air.h: Richter in the air and on the climb, and what the item button does (player_air.c, player_climb.c,
 * player_items.c). What these files call that other areas of player/ own is declared at the end, under "wanted".
 */
#ifndef RONDO_PLAYER_AIR_H
#define RONDO_PLAYER_AIR_H

#include <stdbool.h>
#include <stdint.h>

/* ---- the air: jump, knock-back and fall (player_air.c) ---- */
/* @routine 01BA:3BD RichterStateAir: states 3, 11 and 12; runs the step's handler (steps 0 to 3). */
void player_state_air(void);
/* @routine 01BA:163 RichterStateFall: state 4. */
void player_state_fall(void);
/* @routine 01BA:65E RichterStateLandCrouch: state 10. */
void player_state_land_crouch(void);
/* @routine 01BA:1DD RichterFallAttacking: the floor goes from under an attack. */
void player_fall_attacking(void);
/* @routine 01BA:475 RichterAirAttack: starts an attack in the air. */
void player_air_attack(void);
/* @routine 01BA:34B RichterAirControl: the pad's turn in the air. */
void player_air_control(void);
/* @routine 01BA:451 RichterLandOnColumn: lands on the floor at a column. */
void player_land_on_column(uint8_t column);
/* @routine 01BA:457 RichterLand: lands, the way the fall, the attack and the jump decide. */
void player_land(void);
/* @routine 01BA:485 RichterLandHard: a hard landing. */
void player_land_hard(void);
/* @routine 01BA:4E9 RichterLandAttacking: lands while attacking. */
void player_land_attacking(void);
/* @routine 01BA:522 RichterLandOnMarked: lands on a marked floor. */
void player_land_on_marked(void);
/* @routine 01BA:211 RichterDownOnFirstColumnFloor: down held, not rising, and a floor at the first column (no caller in the record). */
bool player_down_on_first_column_floor(void);
/* @routine 01BA:68B RichterDebrisOnMarkedColumns: debris where a column read under him is marked. */
void player_debris_on_marked_columns(void);
/* @routine 01BA:3A4 RichterOnMarkedUnderFeet: whether the ground under his soles is marked; *row is the row of the tile
   the read met, for player_land_on_marked_feet. */
bool player_on_marked_under_feet(uint8_t *row);
/* @routine 01BA:514 RichterLandOnMarkedFeet: lands on the mark under his feet; `row` from player_on_marked_under_feet. */
void player_land_on_marked_feet(uint8_t row);

/* ---- the climb: states 5 to 8 (player_climb.c) ---- */
/* @routine 01BA:754 RichterStateClimbLow: states 5 and 6. */
void player_state_climb_low(void);
/* @routine 01BB:1B6 RichterStateClimbHigh: states 7 and 8. */
void player_state_climb_high(void);
/* @routine 01BA:717 RichterClimbAttack: starts an attack on the climb. */
void player_climb_attack(void);

/* ---- the item button (player_items.c) ---- */
/* @routine 01BB:7FC RichterTryItemCrash: true when the item crash started. */
bool player_try_item_crash(void);
/* @routine 01BC:129 RichterUseItem: true when the attack button was pressed: he attacks, with g.attack_kind (0 the whip). */
bool player_use_item(void);
/* @routine 01BC:134 RichterUseItemPaid: the use from the hearts on (he attacks, with g.attack_kind). */
void player_use_item_paid(void);
/* @routine 01BC:11A RichterUseItemOrUpPress: as player_use_item, or the use button held and the use direction newly pressed. */
bool player_use_item_or_up_press(void);
/* @routine 01BC:1DF RichterFindItemOut: true when any of slots 5 to 15 holds an object. */
bool player_find_item_out(void);
/* @routine 01BC:113 RichterLatchBits: adds buttons to the ones latched in g.forced_press_b. */
void player_latch_bits(uint8_t buttons);
/* @routine 01BB:909 RichterLatchButtons: keeps the jump and attack presses until a state acts on them. */
void player_latch_buttons(void);

/* ---- wanted: owned by other areas (state, hurt, terrain, object); named as the record names them ---- */
/* state (player_state.h) */
void player_stop_moving(void);                  /* RichterStopMoving */
void player_stop_x(void);                       /* RichterStopX */
void player_pad_overrides_off(void);            /* RichterPadOverridesOff */
void player_fall_gravity(void);                 /* RichterFallGravity: +$38 to the Y speed, held at $0700 */
void player_to_fall(void);                      /* RichterToFall */
void player_to_air(void);                       /* RichterToAir */
void player_stand(void);                        /* RichterStand */
void player_knock_back(void);                   /* RichterKnockBack */
void player_attack_with_animation(uint8_t animation); /* RichterAttackWithAnimation: step 1, whip or item object */
void player_move_stopped(uint8_t move);         /* RichterMoveStopped: x_lo += move; animation stopped; step 0 */
void player_end_item_crash(void);               /* RichterEndItemCrash */
uint8_t player_crash_frame(void);               /* RichterCrashFrame: the animation an item crash shows */
void player_stand_step2_timer(void);            /* RichterStandStep2Timer */
void player_ledge_hurt_a(void);                 /* RichterLedgeHurtA */
void player_ledge_hurt_b(void);                 /* RichterLedgeHurtB */
void player_up_whip_left(void);                 /* RichterUpWhipLeft */
void player_up_whip_right(void);                /* RichterUpWhipRight */
void player_speed_walk(void);                   /* RichterSpeedWalk */
void player_start_hit_script(uint8_t script);   /* RichterStartHitScript */
/* hurt (player_hurt.h, player_leaves.c) */
void player_replace_slots_one_two(void);        /* RichterReplaceSlotsOneTwo */
void player_knock_speed_x(uint8_t side);        /* RichterKnockSpeedX: one pixel a frame, left for 0, right for 1 */
void player_turn_on_pad(void);                  /* RichterTurnOnPad */
void player_count_down_then_stand(void);        /* CountDownThenStand */
uint8_t player_read_at_offset(uint8_t offset);  /* RichterReadAtOffset: the terrain answer at the probe offset */
/* terrain (player_terrain.h) */
void player_read_columns(void);                 /* RichterReadColumns */
bool player_floor_check(uint8_t *column);       /* RichterFloorCheck: false for no floor, else the column */
uint8_t player_solid_under_column(uint8_t column); /* RichterSolidUnderColumn: the answer (0 = solid to stand on) */
bool player_on_marked_floor(void);              /* RichterOnMarkedFloor */
uint8_t player_read_under_feet(uint8_t *row);   /* RichterReadUnderFeet: the answer ($1E below him; 0 off the map); *row the read's row in its tile */
uint8_t player_read_below(uint8_t x, uint8_t row); /* RichterReadBelow: the answer at (x, row) on the first screen down */
void player_lift_by_column(uint8_t column);     /* RichterLiftByColumn */
void player_land_on_floor(void);                /* RichterLandOnFloor */
bool player_ledge_check(void);                  /* RichterLedgeCheck: true at a ledge */
bool player_has_no_footing(void);               /* RichterHasNoFooting */
bool player_jump_pressed(void);                 /* RichterJumpPressed */
bool player_jump_or_climb(void);                /* RichterJumpOrClimb: jump pressed and he may act on it */
/* object (object/object.h) */
void object_clear(uint8_t slot);                /* ClearObject */
void start_debris_burst(uint8_t slot, uint8_t timer); /* StartDebrisBurst (and Richter's copy RichterStartDebrisBurst) */

#endif
