/*
 * maria_objects_internal.h: what the five files of Maria's core objects share (maria_objects*.c) and nobody else.
 *
 * Maria is object 0 of g.objects. Her objects are slots 1 to 15; slots 1 and 2 are her companions. The record names a column by
 * several uses; here they have the names of the use, as macros of a pointer to the object. Until the integrator's
 * maria_internal.h exists these stand in for it, and the constants carry a MARIA_ prefix so that they cannot meet its.
 */
#ifndef RONDO_MARIA_OBJECTS_INTERNAL_H
#define RONDO_MARIA_OBJECTS_INTERNAL_H

#include <stdbool.h>
#include <stdint.h>

#include "data/maria_tables.h"
#include "math/math.h"
#include "player/maria_objects.h"
#include "player/player_internal.h"
#include "system/state.h"

/* ---- the object's columns by their use on her objects ---- */
#define OBJECT_FALL_LO(o) ((o)->work_h)         /* OBJ_FALL_LO: the low byte of the pull maria_object_fall_capped adds to the Y speed */
#define OBJECT_FALL_HI(o) ((o)->work_i)         /* OBJ_FALL_HI: its high byte */
#define OBJECT_HIT_BY_SLOT(o) ((o)->work_o)     /* OBJ_HIT_BY_SLOT: the slot of the object whose hit test found it */
#define OBJECT_ATTACK_POWER(o) ((o)->work_n)    /* OBJ_ATTACK_POWER: the hit an attack object gives */
#define OBJECT_HIT_RESULT(o) ((o)->work_p)      /* OBJ_WORK_P: what the stage's hit handler made of the strike */

enum {
    MARIA_FIRST_OTHER_SLOT = 1, MARIA_COMPANION_1 = 1, MARIA_COMPANION_2 = 2, MARIA_COMPANIONS_END = 3,
    MARIA_FIRST_OBJECT_SLOT = 3, MARIA_OBJECTS_END = 16,    /* slots 3 to 15 */
    MARIA_FIRST_ENEMY_SLOT = 0x10,                          /* a hit by an object of this slot or more is an enemy's */
    MARIA_STATE_CROUCH = 2, MARIA_STATE_HURT = 9,           /* her states that her objects look at */
    MARIA_SPRITE_SET_OBJECTS = 1,                           /* the sprite pattern set of her attack, items and effects */
    MARIA_SPRITE_SET_COMPANION = 3,
    MARIA_OBJECT_MARK = 0x10,                               /* bit 4 of OBJ_SPRITE_ATTR: the mark that flickers an object */
    MARIA_STRIKING = 2                                      /* OBJ_HITBOX_ON of an object that is striking */
};

static inline Object *her(void)
{
    return &g.objects[PLAYER_SLOT];
}

/* An object's speed set from the kernel's (speed, angle) result. */
static inline void object_set_velocity(Object *o, AngleVelocity v)
{
    o->vx_hi = (uint8_t)(v.x >> 8);
    o->vx_lo = (uint8_t)v.x;
    o->vy_hi = (uint8_t)(v.y >> 8);
    o->vy_lo = (uint8_t)v.y;
}

/* maria_objects.c, used by maria_objects_slots.c: @routine 01E1:6A5 MariaObjectPlaceByState: puts a companion (slot 1 or 2) at its
   place beside her for the state she is in. */
void maria_object_place_by_state(unsigned slot);

/* maria_objects_slots.c, used by maria_objects_run.c: @routine 01E1:6EF MariaRunCompanionKind (the run of slots 1 and 2 is
   maria_run_companions: @routine 01E1:6E3 MariaRunCompanions). */
void maria_run_companions(void);

/* maria_objects_attack.c, used by maria_objects_run.c: the handlers of kinds 1 and 5. */
void maria_attack_object(unsigned slot);                /* @routine 01E1:76D MariaAttackObject */
void maria_item5(unsigned slot);                        /* @routine 01E1:8DF MariaItem5 */

#endif
