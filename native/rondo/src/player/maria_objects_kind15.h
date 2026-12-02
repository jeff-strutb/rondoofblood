/*
 * maria_objects_kind15.h: Maria's flying objects of kinds 16, 22 and 15 (her ride on the swooping attack), and what
 * maria_objects_kind15.c and maria_objects_kind19.c want from the rest of her objects.
 *
 * An object is a slot of g.objects, named by an `unsigned` index. The handlers are what her objects' run (area D1) calls
 * for the slot of each kind; each steps the object by its state.
 */
#ifndef RONDO_MARIA_OBJECTS_KIND15_H
#define RONDO_MARIA_OBJECTS_KIND15_H

#include <stdbool.h>
#include <stdint.h>

/* @routine 01E3:5FD MariaKind16: one frame of a kind 16 object (start, fly, wait, drift, circle). Never waits. */
void maria_kind16(unsigned slot);
/* @routine 01E3:71B MariaKind22: one frame of a kind 22 object (the piece that falls sideways). Never waits. */
void maria_kind22(unsigned slot);
/* @routine 01E3:77D MariaKind15: one frame of a kind 15 object (start, fly, swoop, ride, spawn, rain). Never waits. */
void maria_kind15(unsigned slot);

/* ---- wanted (the routines of other Maria areas that these files call; each is her twin of the Richter routine named) ---- */

/* @routine MariaObjectNextState: the object's state counted up (the step of the state cleared). Area E2 (twin of player_object_next_state). */
void maria_object_next_state(unsigned slot);
/* @routine MariaObjectMarkOn / MariaObjectMarkOff: sets / clears the mark bit (bit 4) of the object's sprite attribute. Area E2. */
void maria_object_mark_on(unsigned slot);
void maria_object_mark_off(unsigned slot);
/* @routine MariaObjectStop: the object's X and Y speeds set to zero. Area D1. */
void maria_object_stop(unsigned slot);
/* @routine MariaObjectApplyVelocity: the object moved by its speed, Y then X. Area E2. */
void maria_object_apply_velocity(unsigned slot);
/* @routine MariaObjectMove: moved against the scroll (unless the camera holds still), then by its speed. Area E2. */
void maria_object_move(unsigned slot);
/* @routine MariaObjectFacingVelocity: the object's X speed turned round when it faces left. Area E2. */
void maria_object_facing_velocity(unsigned slot);
/* @routine MariaSetVelocityYFromTable, MariaSetVelocityXFromTable: the object's Y (X) speed from entry `entry` of her table. Area E1. */
void maria_set_velocity_y_from_table(unsigned slot, uint8_t entry);
void maria_set_velocity_x_from_table(unsigned slot, uint8_t entry);
/* @routine MariaObjectSetAnimation: starts the object's animation from its first step. Area E2. */
void maria_object_set_animation(unsigned slot, uint8_t animation);
/* @routine MariaObjectAnimationTick: counts the object's frame on show down; at zero its next step. Area E2. */
void maria_object_animation_tick(unsigned slot);
/* @routine MariaObjectAnimationRunning: steps the object's animation; true when it has ended (the record's Z). Area E2. */
bool maria_object_animation_running(unsigned slot);
/* @routine MariaObjectStartAnimation: starts the object's animation, sprite set 1, and moves it to its next state. Area D1. */
void maria_object_start_animation(unsigned slot, uint8_t animation);
/* @routine MariaObjectFromPlayer: gives the object her facing and her sprite flip, doubled. Area E2. */
void maria_object_from_player(unsigned slot);
/* @routine MariaObjectAtPlayer: puts the object at her place plus the signed offset (across turned round when the object
   faces left). Area E2. */
void maria_object_at_player(unsigned slot, int8_t across, int8_t down);
/* @routine MariaObjectFallCapped: adds the object's own pull (its fall_lo and fall_hi bytes) to its Y speed, held at $0700. Area E2. */
void maria_object_fall_capped(unsigned slot);
/* @routine MariaClaimKind3Slot: claims a slot for a kind 3 object where `slot` is. Area D1. */
void maria_claim_kind3_slot(unsigned slot);

#endif
