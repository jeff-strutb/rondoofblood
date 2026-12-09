/*
 * chain_own.h: the own-state views of object/chain.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_CHAIN_OWN_H
#define RONDO_OBJECT_CHAIN_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

#pragma pack(push, 1)              /* its 16-bit fields keep the original's odd column places */
/* The head's own state. */
typedef OBJECT_OWN_VIEW {
    uint16_t angle;                     /* its angle, 8.8: the whole part is its heading's angle, which its sway moves */
    uint16_t speed;                     /* its speed, 8.8 */
    uint8_t aim;                        /* the angle it lashes toward */
    uint8_t timer;                      /* the frames of a turn or a wait */
    uint8_t ease;                       /* which speed target it eases toward (the blink's mark) */
    uint16_t phase;                     /* its sway's phase: the high byte is the angle whose cosine sways it */
    uint8_t row;                        /* its sway's row */
    uint8_t step;                       /* its step in its pattern of states */
    uint8_t wait;                       /* its wait to its next state, and its collapse's frames */
} ChainHead;
#pragma pack(pop)
OBJECT_OWN_FITS(ChainHead);

/* A link's own state: the same places as the head's for the speed, the aim, the timer and the ease. */
typedef OBJECT_OWN_VIEW {
    uint8_t angle;                      /* its heading */
    uint8_t unused;
    uint16_t speed;                     /* its speed, 8.8 */
    uint8_t aim;                        /* the angle it lashes toward */
    uint8_t timer;                      /* the frames of a turn or a wait */
    uint8_t ease;                       /* which speed target it eases toward */
    uint8_t number;                     /* 0 to 8 */
    uint8_t becomes;                    /* the kind it becomes once launched and landed */
    uint8_t flicker;                    /* its frames of flicker once landed */
} ChainLink;
OBJECT_OWN_FITS(ChainLink);

#endif
