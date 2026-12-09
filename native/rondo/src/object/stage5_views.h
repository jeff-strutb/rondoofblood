/*
 * stage5_views.h: the own state of zStage 5's object kinds that more than one file of the stage reads or writes: one typed view a
 * kind, its fields typed whole values (a value the original split over two places is one native field). Each name below is the
 * view's field for the kinds' code. A kind's view used by one file only is in that file.
 */
#ifndef RONDO_OBJECT_STAGE5_VIEWS_H
#define RONDO_OBJECT_STAGE5_VIEWS_H

#include "object/object.h"

/* ---- kind $26: the mark that leads a group ---- */

#include "object/stage5_views_h_own.h"   /* its own state's views: Stage5GroupMark, Stage5Tossed, Stage5Counter, Stage5Orbiter, Stage5Slasher, Stage5Pale, Stage5Shed, Stage5Carrier */

#define GROUP_LISTS(o) (OBJECT_OWN(Stage5GroupMark, o)->lists)
#define GROUP_PHASE(o) (OBJECT_OWN(Stage5GroupMark, o)->phase)
#define GROUP_SIDE(o) (OBJECT_OWN(Stage5GroupMark, o)->side)
#define GROUP_PHASE_WAIT(o) (OBJECT_OWN(Stage5GroupMark, o)->phase_wait)
#define GROUP_FIRST(o) (OBJECT_OWN(Stage5GroupMark, o)->first)
#define GROUP_LAST(o) (OBJECT_OWN(Stage5GroupMark, o)->last)
static inline uint16_t object_group_timer(Object *o) { return OBJECT_OWN(Stage5GroupMark, o)->timer; }
static inline void object_set_group_timer(Object *o, uint16_t timer) { OBJECT_OWN(Stage5GroupMark, o)->timer = timer; }
static inline uint16_t object_group_angle_wait(Object *o) { return OBJECT_OWN(Stage5GroupMark, o)->angle_wait; }
static inline void object_set_group_angle_wait(Object *o, uint16_t wait) { OBJECT_OWN(Stage5GroupMark, o)->angle_wait = wait; }

/* ---- kinds $28 and $29: what the mark's toss starts: the sideways shot and what it throws ---- */

#define PARENT_SLOT(o) (OBJECT_OWN(Stage5Tossed, o)->parent)
#define TOSSED_COUNT(o) (OBJECT_OWN(Stage5Tossed, o)->count)
#define SIDEWAYS_WAIT(o) (OBJECT_OWN(Stage5Tossed, o)->wait)
#define EXPIRE_PICK(o) (OBJECT_OWN(Stage5Tossed, o)->count)
#define EXPIRE_WAIT(o) (OBJECT_OWN(Stage5Tossed, o)->wait)

/* ---- kind $2A: the counting walker ---- */

#define COUNTER_WAIT(o) (OBJECT_OWN(Stage5Counter, o)->wait)
#define COUNTER_ROW(o) (OBJECT_OWN(Stage5Counter, o)->row)
#define COUNTER_RISE_HEIGHT(o) (OBJECT_OWN(Stage5Counter, o)->rise_height)
#define COUNTER_FACING(o) (OBJECT_OWN(Stage5Counter, o)->facing)

/* ---- kind $2B: the piece that orbits ---- */

#define ORBIT_WAIT(o) (OBJECT_OWN(Stage5Orbiter, o)->wait)
#define ORBIT_COUNT(o) (OBJECT_OWN(Stage5Orbiter, o)->count)
#define ORBIT_ANGLE(o) (OBJECT_OWN(Stage5Orbiter, o)->angle)

/* ---- kind $2C: the walker that slashes and hops ---- */

#define WALKER_WAIT(o) (OBJECT_OWN(Stage5Slasher, o)->wait)
#define WALKER_SIDE(o) (OBJECT_OWN(Stage5Slasher, o)->side)
#define WALKER_PHASES(o) (OBJECT_OWN(Stage5Slasher, o)->phases)
#define WALKER_HOP_WAIT(o) (OBJECT_OWN(Stage5Slasher, o)->hop_wait)
#define WALKER_SLASH_ENDED(o) (OBJECT_OWN(Stage5Slasher, o)->slash_ended)

/* ---- kinds $2A and $2C: the frames they have run (the same place in both views) ---- */

#define FRAME_COUNT(o) (OBJECT_OWN(Stage5Counter, o)->frames)

/* ---- kind $2E: the pale enemy ---- */

#define PALE_FRAMES(o) (OBJECT_OWN(Stage5Pale, o)->frames)
#define PALE_ANGLE(o) (OBJECT_OWN(Stage5Pale, o)->angle)
#define PALE_AIM_ROW(o) (OBJECT_OWN(Stage5Pale, o)->aim_row)
#define PALE_SPARK_COUNT(o) (OBJECT_OWN(Stage5Pale, o)->spark_count)
#define PALE_TURN_COUNT(o) (OBJECT_OWN(Stage5Pale, o)->turn_count)
#define PALE_WAIT(o) (OBJECT_OWN(Stage5Pale, o)->wait)
#define PALE_HELD_SLOT(o) (OBJECT_OWN(Stage5Pale, o)->held_slot)
static inline uint16_t object_pale_speed(Object *o) { return OBJECT_OWN(Stage5Pale, o)->speed; }
static inline void object_set_pale_speed(Object *o, uint16_t speed) { OBJECT_OWN(Stage5Pale, o)->speed = speed; }

/* ---- kind $34, a piece the walker bursts into, and kind $35, the walker's slash ---- */

#define BURST_PIECE_FACE(o) (OBJECT_OWN(Stage5Shed, o)->face)
#define BURST_PIECE_LIFE(o) (OBJECT_OWN(Stage5Shed, o)->life)
#define SLASH_SHOT_FRAME(o) (OBJECT_OWN(Stage5Shed, o)->face)
#define SLASH_SHOT_LIFE(o) (OBJECT_OWN(Stage5Shed, o)->life)

/* ---- kinds $38 and $3C, the carrier (kind $3C uses its count alone): one view of the carrier's own state, shared by stage5_c.c and stage5_d.c ---- */

#endif
