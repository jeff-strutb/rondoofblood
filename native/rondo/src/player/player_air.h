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
/* @routine 01BA:451 RichterLandOnColumn: lands on the floor at a column (the column player_floor_check found). */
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

/* The routines of other areas that these files call are declared in their owners' headers: player_state.h (state: stops, speeds,
   changes of state; also the stage's entry points), player_hurt.h (hurt and the helpers), player_terrain.h (terrain),
   player_camera.h (player_stop_x) and player_internal.h (the object system's routines, wanted). */

#endif
