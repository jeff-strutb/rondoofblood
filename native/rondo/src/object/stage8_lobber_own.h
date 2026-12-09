/*
 * stage8_lobber_own.h: the own-state view of object/stage8_lobber.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE8_LOBBER_OWN_H
#define RONDO_OBJECT_STAGE8_LOBBER_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* Its own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* the steps it walks before it throws */
    uint8_t way;                        /* the way it walks: 0 right, 1 left */
    uint8_t throws;                     /* its throws counted; the low two bits pick its steps after one */
} Stage8Lobber;
OBJECT_OWN_FITS(Stage8Lobber);

#endif
