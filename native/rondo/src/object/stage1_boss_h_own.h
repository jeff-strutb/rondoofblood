/*
 * stage1_boss_h_own.h: the own-state views of object/stage1_boss.h (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE1_BOSS_H_OWN_H
#define RONDO_OBJECT_STAGE1_BOSS_H_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

#pragma pack(push, 1)              /* its 16-bit fields keep the original's odd column places */
/* The boss's own state. */
typedef OBJECT_OWN_VIEW {
    uint16_t timer;                     /* frames left of the phase (BOSS_COUNT: always set whole before it is counted down, never below
                                           0 before it is tested), and the 16-bit countdowns of states 1 and 9 and of the death's sub-state 8 */
    uint8_t clock;                      /* counted up every frame; its low five bits time the random script */
    uint8_t angle;                      /* the angle of its circle */
    uint8_t swing_angle;                /* the angle its swing in Y takes the cosine of */
    uint8_t mode;                       /* which of its shapes it is in; the object that follows it picks its frame by it */
    uint8_t phase_count;                /* frames left of its spin phase (the fireball's hit sets it from a table) */
    uint8_t scripts_on;                 /* not zero: it starts scripts at random */
    uint8_t pushes;                     /* not zero: it pushes the player */
    uint8_t spawn_held;                 /* not zero: it drops no new pickup (OBJ_SPAWN_HELD) */
    uint8_t piece_count;                /* frames left of the pieces it sheds when hit */
    uint16_t radius;                    /* the radius of its spiral out, 8.8 */
} Stage1Boss;
#pragma pack(pop)
OBJECT_OWN_FITS(Stage1Boss);

/* The fireball (kind $29): frames left of its flight toward the player, and then of its wait; the order the boss gives it (1 new,
   2 again: it flies away). */
typedef OBJECT_OWN_VIEW {
    uint8_t unused;
    uint8_t count;
    uint8_t order;
} Stage1Fireball;
OBJECT_OWN_FITS(Stage1Fireball);

/* A piece the boss throws (kinds $2A, $2F): its number, which picks its speed or its flash. */
typedef OBJECT_OWN_VIEW { uint8_t number; } Stage1BossPiece;
OBJECT_OWN_FITS(Stage1BossPiece);

/* The sequence object (kind $20): the frames of the phase, the fall of the scroll it just made (the objects that sink read it),
   its step in the scroll's table, and whether the boss's arrival has begun. */
typedef OBJECT_OWN_VIEW {
    uint8_t timer;
    int8_t fall;
    uint8_t step;
    uint8_t unused[2];
    uint8_t arrived;
} Stage1Sequence;
OBJECT_OWN_FITS(Stage1Sequence);
OBJECT_OWN_PLACE(Stage1Sequence, arrived, 5);

#endif
