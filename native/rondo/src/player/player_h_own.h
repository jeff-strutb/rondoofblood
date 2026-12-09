/*
 * player_h_own.h: the own-state view of player/player.h (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_PLAYER_PLAYER_H_OWN_H
#define RONDO_PLAYER_PLAYER_H_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* The player's own state (Richter's and Maria's, slot 0), which the stages' objects set where they take hold of him. */
typedef OBJECT_OWN_VIEW {
    uint8_t fall_drift_delay;           /* frames until a fall's small drift in X */
    union {
        uint8_t pad_force_frames;       /* frames the forced pad lasts */
        uint8_t tally_wait;             /* in the stage's tally: the wait */
    };
    union {
        uint8_t pad_forced;             /* the forced pad */
        uint8_t tally_step;             /* in the stage's tally: its step */
    };
    uint8_t state_before_hit;
    uint8_t step_before_hit;
    uint8_t hit_frames;
    uint8_t death_count;                /* in the death: its steps left (Maria's dissolve clock) */
    uint8_t death_progress;             /* in the death: the progress the stage's rows of points keep (Maria's dissolve phase) */
    bool knock_right;                   /* the hit throws him or her to the right */
    bool knock_forward;                 /* Maria's: the hit knocks her the way she faces (added to her hurt animations) */
} PlayerOwn;
OBJECT_OWN_FITS(PlayerOwn);

#endif
