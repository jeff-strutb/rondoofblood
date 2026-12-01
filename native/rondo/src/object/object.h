/*
 * object.h: the object system's core, shared by every area that has objects (the stages' enemies, bosses and items,
 * Richter and Maria, the scenes' objects). An object is a slot of g.objects[] (state.h `Object`); a slot is an
 * `unsigned` index. The slots below OBJECT_FIRST_ENEMY belong to the player and what travels with it.
 * Written from src/rondo/object (lifecycle.c, motion.c, spawn.c).
 *
 * Routines of other areas this core calls, or that call it, are listed under "wanted" in their owner's header.
 */
#ifndef RONDO_OBJECT_H
#define RONDO_OBJECT_H

#include <stdbool.h>
#include <stdint.h>

#include "system/state.h"

#define OBJECT_FIRST_ENEMY 0x10u        /* the first slot the loop runs and the first ClearEnemySlots empties */
#define OBJECT_END_ENEMY 0x54u          /* one past the last slot ClearEnemySlots empties */
#define OBJECT_END 0x58u                /* one past the last slot the loop runs (OBJECT_SLOTS) */

/* What stepping an object's animation list did (StepObjectFrames). */
typedef enum FrameStep { FRAME_HELD, FRAME_CHANGED, FRAME_LIST_ENDED } FrameStep;

/* @routine 0046:1ED ClearObject, 0046:1E7 ClearObjectInY: empties a slot altogether, every field. */
void object_clear(unsigned slot);
/* @routine 0046:20B ClearObjectExceptPlace: empties a slot but leaves where it is (its identity, state, sprite set,
   frame and position stay; the rest, the facing and the attribute included, is zero). */
void object_clear_except_place(unsigned slot);
/* @routine 0046:28D ClearEnemySlots: empties the slots OBJECT_FIRST_ENEMY to OBJECT_END_ENEMY less one. */
void object_clear_enemies(void);

/* @routine 0045:61B ApplyVelocityX, 0045:5F6 ApplyVelocityY, 0045:5D2 ApplyVelocity: the 16.8 position moved by the
   8.8 velocity (sign extended). */
void object_apply_velocity_x(unsigned slot);
void object_apply_velocity_y(unsigned slot);
void object_apply_velocity(unsigned slot);
/* @routine 0046:32D NegateVelocityX, 0046:343 NegateVelocityY: the velocity word replaced by its negative. */
void object_negate_velocity_x(unsigned slot);
void object_negate_velocity_y(unsigned slot);

/* @routine 0047:15F CopyObjectPlace, 0047:184 CopyObjectPlaceBack: the six position bytes of `from` into `to`. */
void object_copy_place(unsigned from, unsigned to);
/* @routine 0047:15C StartObjectAtPlace: a new object of `kind` in `to`, where `from` is. */
void object_start_at_place(uint8_t kind, unsigned from, unsigned to);

/* @routine 0047:18A StepObjectFrames: steps the object's animation along `list`, pairs of (frames to hold, frame)
   ended by a hold of 0; an ended list starts over from nothing. */
FrameStep object_step_frames(unsigned slot, const uint8_t *list);

/* @routine 0047:3C8 FindFreeSlotFrom30, 0047:3DB FindFreeSlotFrom20, 0047:3DF FindFreeSlotFrom50: the first slot in
   [first, end) with no kind, emptied; -1 when there is none. The original's three ranges: 0x30-0x3F, 0x20-0x3F, 0x50-0x53. */
int object_find_free(unsigned first, unsigned end);

/* @routine 0047:0E6 LoadObjectRecord: starts the object of the kind already in the slot from the stage overlay's
   record for that kind, and moves it on one state. Returns the record's flag (bit 3 of its fourth byte). */
bool object_load_record(unsigned slot);

#endif
