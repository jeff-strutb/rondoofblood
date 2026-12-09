/*
 * stage12_flyers_own.h: the own-state views of object/stage12_flyers.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE12_FLYERS_OWN_H
#define RONDO_OBJECT_STAGE12_FLYERS_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

typedef OBJECT_OWN_VIEW {
    uint8_t angle;                      /* place 0 */
    uint8_t frames;                     /* place 1: counts every frame */
    uint16_t speed;                     /* places 2 (high) and 3 (low): 8.8 */
} Stage12Bit;
OBJECT_OWN_FITS(Stage12Bit);

typedef OBJECT_OWN_VIEW {
    uint8_t angle;                      /* place 0: its heading */
    uint16_t speed;                     /* place 1: its speed, 8.8, which falls by 1 whole pixel a frame to 0 */
} Stage12Scatter;
OBJECT_OWN_FITS(Stage12Scatter);

typedef OBJECT_OWN_VIEW {
    uint8_t angle;                      /* place 0: its heading */
    uint16_t speed;                     /* places 1 (high) and 2 (low): 8.8 */
    uint8_t bob;                        /* place 3: its Y speed's angle */
    uint8_t frames;                     /* place 4: counts every frame */
} Stage12Hover;
OBJECT_OWN_FITS(Stage12Hover);

#endif
