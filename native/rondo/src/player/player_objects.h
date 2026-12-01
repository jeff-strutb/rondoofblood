/*
 * player_objects.h: the objects Richter owns, slots 1 to 15 of g.objects: the companions in slots 1 and 2 (his hit flash, his
 * trailing puffs), his whip (kind 1) and its spark, what he throws and uses (kinds 2 to 20) and the pieces of his death.
 *
 * Slot 0 is Richter himself (player_state.c and the rest of player/). The original ran these from his overlay: slots 1 and 2 by
 * RichterCompanions, slots 3 to 15 by the kind each holds (RichterObjectByKind), and after his death the pieces. The kinds are
 * numbered by what the slot's kind byte holds; each kind's handler steps its object by its state.
 */
#ifndef RONDO_PLAYER_OBJECTS_H
#define RONDO_PLAYER_OBJECTS_H

#include <stdbool.h>
#include <stdint.h>

#include "system/wait.h"

/* @routine 01BD:3A7 RichterObjects ($A009, StagePlayerObjects 024D:0B1): one frame of the objects he owns: slots 1 and 2 as
   companions, then each of slots 3 to 15 by its kind. Never waits. (Declared in player.h too.) */
WaitRun player_objects(void);
/* @routine 01BD:076 RichterDeathObjects ($A00F, StageDeathFall 024D:7DE): one frame of his death: his own object falling and
   flying apart, then each of slots 1 to 15 as a piece of him. Never waits. */
WaitRun player_death_objects(void);

/* ---- wanted: routines of other areas these files call (the record's names, snake_case, the prefix player_) ---- */

/* state area (richter_state.c) */
/* @routine 01B9:2D7 RichterStartHitScript: starts `script` on the player's script slot. */
void player_start_hit_script(uint8_t script);
/* @routine 01B9:1B6 RichterDeathSound: fades the music out and plays the death's sound. */
void player_death_sound(void);

/* hurt area (player_leaves.c, player_states.c: routines of Richter's overlay that his objects share) */
/* @routine 01BD:01B RichterFlagsAgainstFour: true when his animation's step (OBJ_ANIMATION_AT) is 4: the point in his attack
   at which a thrown item leaves his hand. */
bool player_flags_against_four(void);
/* @routine 01BC:7BC SetVelocityYFromTable, 01BC:7DD SetVelocityXFromTable: the object's Y (X) speed, a word, from entry
   `entry` of PT_OBJECT_SPEEDS_Y (PT_OBJECT_SPEEDS_X). */
void player_set_velocity_y_from_table(unsigned slot, uint8_t entry);
void player_set_velocity_x_from_table(unsigned slot, uint8_t entry);
/* @routine 01C0:063 NegateVelocityXIfFacingLeft: the object's X speed turned round when it faces left. */
void player_negate_velocity_x_if_facing_left(unsigned slot);
/* @routine 01BE:174 ClearObjectIfOffRange: empties the object when it is off the map above or below, or far to the side. */
void player_clear_object_if_off_range(unsigned slot);
/* @routine 01C0:129 ClearObjectInYAndCopyPlace: empties `target`, then gives it the X and Y (low and high bytes) of `source`. */
void player_clear_object_in_y_and_copy_place(unsigned source, unsigned target);
/* @routine 01BE:567 MoveObjectUpBySigned: moves the object up by the signed byte `amount` (a tile read's depth). */
void player_move_object_up_by_signed(unsigned slot, uint8_t amount);
/* @routine 01BE:4E6 NudgeAngleByVelocityAndScroll: moves the object's angle pair (OBJ_WORK_F and G, count OBJ_WORK_H). */
void player_nudge_angle_by_velocity_and_scroll(unsigned slot);
/* @routine 01BD:7C9 ObjectTouchesPlayerBox: true when the object lies within the box around the player (the record answers 0
   for in). */
bool player_object_touches_player_box(unsigned slot);

/* stage area (the stage overlay's vectors at $8006 and $8009) */
/* The stage overlay's tile read at the world point (x, y) (@routine 050F:67F TerrainTileRead and its copies): the tile's
   attribute, 0 for none; *depth how far into the tile the point lies, down (the record's zTemp02 after the read). */
uint8_t stage_tile_read(uint16_t x, uint16_t y, uint8_t *depth);
/* The stage overlay's vector at $8009 (@routine 024F:2D9 ClearStageBitRowsFour and its copies): clears the stage's bit in four
   rows of the video memory words from `address`; `progress` goes in and what the stage leaves in it comes back. */
uint8_t stage_clear_bit_rows(uint16_t address, uint8_t progress);

#endif
