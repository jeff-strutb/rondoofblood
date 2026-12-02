/*
 * maria_e2.h: Maria's questions about the ground and the helpers of the objects she owns (the twins of Richter's
 * player_terrain.c and of the shared routines of his objects).
 *
 * Maria is object 0 of g.objects, as Richter is. Her tables are read through data/maria_tables.h. Her overlay keeps its own copy of each routine; the bodies are the same as his
 * with her tables, with these differences: three probe columns for blocked and ledge, not two; a lift above the top of the map
 * leaves her Y at 0, not 2; her lift by a column does not clear its depth; her wall probe starts its columns by her own states;
 * her ledge's third column counts only with the pad. Types are those of player_terrain.h.
 */
#ifndef RONDO_MARIA_E2_H
#define RONDO_MARIA_E2_H

#include <stdbool.h>
#include <stdint.h>

#include "player/player_terrain.h"

/* ---- terrain: reads of the map around her (maria_e2_terrain.c) ----------------------------------------------------------- */

/* @routine 01E0:21B MariaReadIfOnPage is private to maria_wall. */
/* @routine 01E0:20E MariaReadBelow: the map at X `x` and her Y low byte plus `dy`; nothing when the sum passes 255. */
TerrainPoint maria_read_below(uint8_t x, uint8_t dy);
/* @routine 01E0:1F9 MariaReadAbove: the map at X `x` and her Y low byte plus `dy` (usually negative); nothing when the add does
   not carry (a row above the top of the map). */
TerrainPoint maria_read_above(uint8_t x, uint8_t dy);
/* @routine 01E0:204 MariaReadOnScreen: the map at X `x` and her full Y plus `dy`; always read. */
TerrainPoint maria_read_on_screen(uint8_t x, uint8_t dy);
/* @routine 01DE:1E2 MariaReadUnderFeet: the map under her feet, $1E below her position, at her own X. */
TerrainPoint maria_read_under_feet(void);
/* @routine 01E0:220 MariaColumnOffset: how far across probe column `column` (0 to 4) lies from her X, by the way she faces. A
   signed byte (add it to X with wrap). */
uint8_t maria_column_offset(unsigned column);

/* ---- terrain: the five columns, the floor, the wall (the camera's contract too: player_terrain.h) -------------------------- */

/* @routine 01E0:63F MariaReadColumns (the overlay's $A006; PlayerMoved in the camera when her overlay is resident): reads the five
   columns $16 below her into g.column_hit, g.column_row and g.column_x. */
void maria_read_columns(void);
/* @routine 01E0:639 MariaReadColumnsHigh: the same read $0B below her. */
void maria_read_columns_high(void);
/* @routine 01E0:683 MariaWallPushed, 01E0:68A MariaWall (the overlay's $A021; PlayerWall in the camera when hers is resident):
   does she run into a wall on `side` (0 right, 1 left). Same result as player_wall. */
PlayerWallProbe maria_wall(uint8_t side);
/* @routine 01E0:6E5 MariaFloor (the overlay's $A024; PlayerFloor in the camera when hers is resident): reads the five columns and,
   with a floor under her, lifts her out of it (above the top of the map her Y becomes 0). True when she stands on a floor and is
   not being pushed up through it. */
bool maria_floor(void);
/* @routine 01E0:5D8 MariaFloorOddScreen, 01E0:5DE MariaFloorCheck: after maria_read_columns, is there a floor under her and at
   which column (*column, 0 to 2; may be NULL). Clears the push's floor and lift bits in g.player_push as it goes. */
bool maria_floor_check(uint8_t *column);
/* @routine 01DE:1C9 MariaSolidUnderColumn: does column `column`, $0E below her, hold a solid tile (bit 0 and not bit 7). */
bool maria_solid_under_column(unsigned column);
/* @routine 01E0:390 MariaHasNoFooting: after maria_read_columns: no floor found, or the floor's column is solid $0E below her.
   True means she falls. */
bool maria_has_no_footing(void);
/* @routine 01E0:5A4 MariaLiftByColumn: lifts her out of the floor by how deep column `column` read (g.column_row, signed); above
   the top of the map her Y becomes 0. The depth is NOT cleared (Richter's does). */
void maria_lift_by_column(unsigned column);
/* @routine 01E0:59E MariaLandOnFloor: if there is a floor under her (maria_floor_check), lifts her out of it. True when there was. */
bool maria_land_on_floor(void);

/* ---- terrain: the pad's questions, the ladder and the ledges ------------------------------------------------------------- */

/* @routine 01E0:373 MariaUpHeld: the direction the record calls up is held (pad bit 6). */
bool maria_up_held(void);
/* @routine 01E0:389 MariaJumpPressed: the jump button was newly pressed (pad bit 0). */
bool maria_jump_pressed(void);
/* @routine 01E0:39E MariaLadderCheck (with 01E0:3FD MariaLadderPoint): is there something to climb down from here (as
   player_ladder_check). */
bool maria_ladder_check(void);
/* @routine 01E0:565 MariaLedgeCheck (with MariaLedgeLow 01E0:574, MariaLedgeHigh 01E0:588): after maria_read_columns, does a low or
   a high column in front of her give her a ledge to take hold of; none while a push holds her on the floor. The third of her
   three columns counts only with the pad held. Result as player_ledge_check. */
Ledge maria_ledge_check(void);

/* ---- terrain: Maria's own marked-column probes (no copy in Richter's overlay) ----------------------------------------------- */

/* @routine 01E0:325 MariaMarkedAbove: her three columns read 4 rows above her, each a pixel nearer her middle: true when one has the
   tile's bit 2. */
bool maria_marked_above(void);
/* @routine 01E0:34B MariaFeetMarked: her three columns read 4 rows below her: g.feet_on_mark becomes 1 when one has the tile's bit
   2, else 0. Returns that. */
bool maria_feet_marked(void);
/* @routine 01E0:36F MariaUpOrMarkedAbove: true when a column above her has the tile's bit 2, or else when up is held. */
bool maria_up_or_marked_above(void);

/* ---- objects: what every object of hers does (maria_e2_objects.c) ----------------------------------------------------------- */

/* @routine 01E1:37C MariaObjectMarkOn: sets bit 4 of the object's sprite attribute. */
void maria_object_mark_on(unsigned slot);
/* @routine 01E1:397 MariaObjectTake2FE8: gives the object her sprite flip, doubled. */
void maria_object_take2fe8(unsigned slot);
/* @routine 01E1:387 MariaObjectFromPlayer: gives the object her sprite flip, doubled, and her facing. */
void maria_object_from_player(unsigned slot);
/* @routine 01E1:703 MariaObjectSlot: the handler of a slot with no object (kind 0), and of a companion of kind 0: nothing. */
void maria_object_slot(unsigned slot);
/* @routine 01E1:589 MariaObjectNextState: the object's state counted up. */
void maria_object_next_state(unsigned slot);
/* @routine 01E1:4EC MariaObjectAtPlayer: puts the object at her place plus the signed offset (across turned round when the object
   faces left). */
void maria_object_at_player(unsigned slot, int8_t across, int8_t down);
/* @routine 01E1:27C MariaObjectAddXLow, 01E1:284 MariaObjectAddXHigh: the object's X moved by a word. */
void maria_object_add_x(unsigned slot, uint16_t amount);
/* @routine 01E4:5A7 MariaObjectSetAnimation (with 01E4:5C8 MariaObjectAnimationList): starts the object's animation from its first
   step. */
void maria_object_set_animation(unsigned slot, uint8_t animation);
/* @routine 01E4:595 MariaObjectAnimationTick: counts the object's frame on show down; at zero the next step of its list. */
void maria_object_animation_tick(unsigned slot);
/* @routine 01E4:58C MariaObjectAnimationRunning: steps the object's animation; true when it has ended (timer $FF). */
bool maria_object_animation_running(unsigned slot);
/* The same function, under the name area D2's files use. */
bool maria_object_animation_ended_after_tick(unsigned slot);
/* @routine 01E1:2CB MariaObjectFallCapped: the object's Y speed made larger by its own pull (work_h low byte, work_i high byte),
   held at $0700. */
void maria_object_fall_capped(unsigned slot);
/* @routine 01E1:328 MariaObjectAgainstScroll: the object moved by the negative of this frame's scroll on both axes. */
void maria_object_against_scroll(unsigned slot);
/* @routine 01E1:361 MariaObjectApplyVelocity: the object moved by its speed, Y then X. */
void maria_object_apply_velocity(unsigned slot);
/* @routine 01E1:358 MariaObjectMove: the object moved against the scroll (unless the camera holds still), then by its speed. */
void maria_object_move(unsigned slot);
/* @routine 01E1:369 MariaObjectFacingVelocity: the object's X speed turned round when it faces left. */
void maria_object_facing_velocity(unsigned slot);
/* @routine 01E1:677 MariaObjectClear: the object's slot emptied. */
void maria_object_clear(unsigned slot);
/* @routine 01E2:080 MariaObjectAccelerate: adds to the object's X speed the step for the way it faces; true when the speed's sign
   changed. */
bool maria_object_accelerate(unsigned slot);
/* @routine 01E2:0A6 MariaObjectNearPlayer: true when the object is at her (see the function). */
bool maria_object_near_player(unsigned slot);
/* @routine 01DE:48B MariaClaimSlotsB: takes every free one of slots $0B to $0E for an object of kind $18. */
void maria_claim_slots_b(void);
/* @routine 01DE:7D7 MariaClearSlotAsKind: empties the slot and gives it `kind`. */
void maria_clear_slot_as_kind(unsigned slot, uint8_t kind);
/* @routine 01DE:7BA MariaReplaceSlotsOneTwo: slots 1 and 2 emptied as kind 4, each unless it holds kind 1 or 2. */
void maria_replace_slots_one_two(void);
/* The same with another kind: MariaReplaceSlotsOneTwoKind5 (maria_ground.c, worker A) enters MariaReplaceSlotsOneTwo past its
   load of 4 with Y 5; its native calls this with 5. */
void maria_replace_slots_one_two_as(uint8_t kind);

#endif
