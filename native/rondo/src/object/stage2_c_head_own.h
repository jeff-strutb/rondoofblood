/*
 * stage2_c_head_own.h: the own-state view of object/stage2_c_head.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE2_C_HEAD_OWN_H
#define RONDO_OBJECT_STAGE2_C_HEAD_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* The head's own state. */
typedef OBJECT_OWN_VIEW {
    uint16_t turn;                      /* the body's angle on the swing, 8.8 (the step adds to the whole word, the carry running up) */
    uint16_t size_x;                    /* the swing's size along X, 8.8 */
    uint16_t size_y;                    /* the swing's size along Y, 8.8 */
    uint8_t aim_angle;                  /* the angle from the body to the player, when the head is aimed */
    uint8_t count;
    uint8_t saved_substate;
    uint8_t angle_step;                 /* how far the angle steps a frame */
} Stage2Head;
OBJECT_OWN_FITS(Stage2Head);

#endif
