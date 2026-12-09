/*
 * stage12_more_own.h: the own-state views of object/stage12_more.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE12_MORE_OWN_H
#define RONDO_OBJECT_STAGE12_MORE_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* place 0 (work_d): frames to wait before it fires */
} Stage12Arena;
OBJECT_OWN_FITS(Stage12Arena);

typedef OBJECT_OWN_VIEW {
    uint8_t angle;                      /* place 0 (work_d): the angle it circles by, opening to $8E */
    uint8_t wait;                       /* place 1 (work_e): frames to wait, and later the count its throws are taken from */
} Stage12Thrower;
OBJECT_OWN_FITS(Stage12Thrower);

typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* place 0 (work_d) */
} Stage12Rush;
OBJECT_OWN_FITS(Stage12Rush);

typedef OBJECT_OWN_VIEW {
    uint8_t mirrored;                   /* place 0 (work_d): 1 for the kind's mirrored places (its creator sets the facing here) */
    uint8_t wait;                       /* place 1 (work_e): frames to rise, then to wait */
    uint8_t carried;                    /* place 2 (work_f): frames left of the carry's pause after the player left it */
} Stage12Carrier;
OBJECT_OWN_FITS(Stage12Carrier);

typedef OBJECT_OWN_VIEW {
    uint8_t angle;                      /* place 0 (work_d): the angle it flies at; its bits 4 to 6 pick its frame list */
    uint8_t wait;                       /* place 1 (work_e): frames it drifts across for */
    uint16_t speed;                     /* places 2 and 3 (work_f high, work_g low): its speed, 8.8 */
    uint8_t target;                     /* place 4 (work_h): the angle it turns toward */
    uint8_t turn;                       /* place 5 (work_i): 0 or 1, the half turn it turns by (its creator sets it) */
} Stage12Spinner;
OBJECT_OWN_FITS(Stage12Spinner);

#endif
