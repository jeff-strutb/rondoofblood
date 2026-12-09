/*
 * stage2_c_chain_own.h: the own-state views of object/stage2_c_chain.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE2_C_CHAIN_OWN_H
#define RONDO_OBJECT_STAGE2_C_CHAIN_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* A segment's own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t angle;                      /* the segment's angle on the creature */
    int16_t swing_speed;                /* 8.8 signed, in angle steps a frame; negative when swinging back */
    uint8_t head_list;                  /* the head's list number (0 to 2); the flying head's swing size */
    uint8_t remains_count;              /* pieces thrown so far */
} Stage2Segment;
OBJECT_OWN_FITS(Stage2Segment);

/* The wobbling shot's (kind $3B) own state. */
typedef OBJECT_OWN_VIEW {
    int16_t drift;                      /* its drift down, 8.8 signed, added to Y each frame */
    uint8_t flip;                       /* flips between $00 and $80 each frame */
    uint8_t wobble_angle;               /* the angle of its sine wobble */
} WobblingShot;
OBJECT_OWN_FITS(WobblingShot);

#endif
