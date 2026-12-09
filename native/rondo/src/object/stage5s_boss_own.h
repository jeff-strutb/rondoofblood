/*
 * stage5s_boss_own.h: the own-state view of object/stage5s_boss.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE5S_BOSS_OWN_H
#define RONDO_OBJECT_STAGE5S_BOSS_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

typedef OBJECT_OWN_VIEW {
    uint8_t wait;
    uint8_t move_wait;                  /* frames to its next move on the shore */
    uint8_t walk_dir;
    uint8_t frames;                     /* counts every frame */
    uint8_t marks_passed;               /* the health thresholds it has passed */
    uint16_t wave_angle;                /* the angle of its swim's bob and its wave's sweep, 8.8 (angle_of, set_angle) */
    uint8_t wave;                       /* the wave it sweeps (0 to 3) */
    uint8_t next_sound;                 /* the angle at which its wave next sounds $A3; 0 none */
} Stage5sBoss;
OBJECT_OWN_FITS(Stage5sBoss);

#endif
