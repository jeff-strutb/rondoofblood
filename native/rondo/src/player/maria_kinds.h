/*
 * maria_kinds.h: Maria's objects of kinds 2 (a walker of the terrain), 12 (item 4's second object), 10 (the object of her
 * sequence), 17, 23 and 24 (the pieces of her item 6), as the frame's run of her objects calls them.
 *
 * Files: maria_kind2.c, maria_kind10.c (with kind 12), maria_kind23.c (with kinds 17 and 24). Each handler steps one object, the
 * slot of g.objects it is given, by that object's state. Slot 0 is Maria herself. None waits.
 */
#ifndef RONDO_MARIA_KINDS_H
#define RONDO_MARIA_KINDS_H

#include <stdbool.h>
#include <stdint.h>

#include "system/state.h"

/* ---- exported: the handlers (the run of her objects picks them by the kind byte) ---- */
/* @routine 01E2:14B MariaKind2: one frame of a kind 2 object. */
void maria_kind2(unsigned slot);
/* @routine 01E2:5B0 MariaItem4Extra: one frame of a kind 12 object. */
void maria_item4_extra(unsigned slot);
/* @routine 01E2:671 MariaSequenceObject: one frame of a kind 10 object. */
void maria_sequence_object(unsigned slot);
/* @routine 01E4:3DD MariaKind17: one frame of a kind 17 object. */
void maria_kind17(unsigned slot);
/* @routine 01E4:464 MariaKind23: one frame of a kind 23 object. */
void maria_kind23(unsigned slot);
/* @routine 01E4:513 MariaKind24: one frame of a kind 24 object. */
void maria_kind24(unsigned slot);

/* Maria's object is slot 0 of g.objects. */
static inline Object *maria_kind_player(void)
{
    return &g.objects[0];
}

/* ---- wanted from the other Maria areas (record names in snake_case; none of these exists in the tree yet) ---- */
/* D1 (maria_objects*.c; the twins of the object helpers are also written by E2): */
/* @routine MariaObjectFromPlayer: gives the object her facing and her sprite flip, doubled. */
void maria_object_from_player(unsigned slot);
/* @routine MariaObjectAtPlayer: puts the object at her place plus the signed offset (across turned round when it faces left). */
void maria_object_at_player(unsigned slot, int8_t across, int8_t down);
/* @routine MariaObjectAtPlayerPlace: puts the object exactly where she is. */
void maria_object_at_player_place(unsigned slot);
/* @routine MariaSetVelocityXFromTable / MariaSetVelocityYFromTable: the object's X (Y) speed from entry `entry` of her table. */
void maria_set_velocity_x_from_table(unsigned slot, unsigned entry);
void maria_set_velocity_y_from_table(unsigned slot, unsigned entry);
/* @routine MariaObjectFacingVelocity: turns the object's X speed round when it faces left. */
void maria_object_facing_velocity(unsigned slot);
/* @routine MariaObjectHitByChecked: true when the object takes the hit its hit test found (its hitbox goes off, its work_d
   counts one down); false otherwise. Clears its hit-by slot either way. */
bool maria_object_hit_by_checked(unsigned slot);
/* @routine MariaObjectMove: moves the object by its speed, and against the scroll unless the camera holds still (mode $17). */
void maria_object_move(unsigned slot);
/* @routine MariaObjectFallCapped: adds the object's own pull (work_h, work_i) to its Y speed, held at $0700. */
void maria_object_fall_capped(unsigned slot);
/* @routine MariaObjectAgainstScroll: moves the object by the negative of the frame's scroll on both axes. */
void maria_object_against_scroll(unsigned slot);
/* @routine MariaObjectAnimationTick: counts the object's animation timer down; at zero the next step of its list. */
void maria_object_animation_tick(unsigned slot);
/* @routine MariaObjectAnimationRunning: steps the object's animation; true when it has ended. */
bool maria_object_animation_ended_after_tick(unsigned slot);
/* @routine MariaObjectSetAnimation: starts the object's animation from its first step. */
void maria_object_set_animation(unsigned slot, uint8_t animation);
/* @routine MariaObjectStartAnimation: starts the animation, sprite set 1, and moves the object to its next state. */
void maria_object_start_animation(unsigned slot, uint8_t animation);
/* @routine MariaObjectNextState: the object's state counted up (its substate cleared). */
void maria_object_next_state(unsigned slot);
/* @routine MariaObjectStopX / MariaObjectStopY: the object's X (Y) speed and fraction cleared. */
void maria_object_stop_x(unsigned slot);
void maria_object_stop_y(unsigned slot);
/* @routine MariaObjectMarkOn: sets the object's mark (bit 4 of its sprite attribute). */
void maria_object_mark_on(unsigned slot);
/* @routine MariaObjectNearPlayer: true when the object is at her (within 4 across and $12 down of her point). */
bool maria_object_near_player(unsigned slot);
/* @routine MariaObjectAbovePlayer: puts the object above her. */
void maria_object_above_player(unsigned slot);
/* @routine MariaObjectFrameFromPlayer: the object's frame taken from hers. */
void maria_object_frame_from_player(unsigned slot);
/* The terrain at a point offset from the object by (across, down), signed bytes. `depth` (may be NULL) gets how far into the
   tile the point lies (the record's zTemp02: a point past the bottom of the first screen gives the Y low byte of the sum). */
/* @routine MariaObjectProbeAt (and MariaObjectProbe with the offsets in zTemp04-07): the whole answer of the tile. */
uint8_t maria_object_probe_at(unsigned slot, int8_t across, int8_t down, uint8_t *depth);
/* @routine MariaObjectProbeAtBit1: the answer's bit 1. */
uint8_t maria_object_probe_at_bit1(unsigned slot, int8_t across, int8_t down);
/* @routine MariaObjectProbeAtSolid: the answer's bits 0 and 4. */
uint8_t maria_object_probe_at_solid(unsigned slot, int8_t across, int8_t down);
/* @routine MariaObjectProbeBelowAny: straight below by `down`, the answer's bits 0, 4 and 5. */
uint8_t maria_object_probe_below_any(unsigned slot, int8_t down, uint8_t *depth);
/* @routine MariaObjectProbeBelow: straight below by `down`, the answer's bits 0 and 4, or 0 when the read is negative (bit 7). */
uint8_t maria_object_probe_below(unsigned slot, int8_t down);
/* D4 (maria_objects_items.c, maria_objects_items2.c): */
/* @routine MariaObjectFallStart7: the object starts falling ($0038 a frame) with animation 7. */
void maria_object_fall_start7(unsigned slot);
/* @routine MariaItem6PieceHitbox: the hitbox of one of item 6's pieces. */
void maria_item6_piece_hitbox(unsigned slot);

#endif
