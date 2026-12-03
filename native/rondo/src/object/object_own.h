/*
 * object_own.h: a kind's typed view of its object's own state (Object.own). A kind declares its view as an OBJECT_OWN_VIEW
 * struct whose fields stand at the original's places (byte 0 the column at $34B8, then a byte a column to byte 12 at $38D8),
 * using OWN_AT padding to reach a place, with a value the original split over two columns kept as one native field at the first
 * column's place; then reads and writes its state only through OBJECT_OWN. Another kind that sets this kind's state (its
 * spawner) uses the same view.
 */
#ifndef RONDO_OBJECT_OWN_H
#define RONDO_OBJECT_OWN_H

#include <stdint.h>

#include "system/state.h"

/* The places of the original's columns in Object.own. */
enum OwnPlace {
    OWN_34B8, OWN_3510, OWN_3568, OWN_35C0, OWN_3618, OWN_3670, OWN_36C8, OWN_3720, OWN_3778, OWN_37D0, OWN_3828, OWN_3880,
    OWN_38D8
};

_Static_assert(OWN_38D8 + 1 == OBJECT_OWN_BYTES, "OwnPlace follows Object.own");

/* A view: its fields lie at their places with no padding of the compiler's. */
#define OBJECT_OWN_VIEW struct __attribute__((packed))

/* The view `Type` of object `o`'s own state. */
#define OBJECT_OWN(Type, o) ((Type *)(o)->own)

/* Checks a view fits the own state. */
#define OBJECT_OWN_FITS(Type) _Static_assert(sizeof(Type) <= OBJECT_OWN_BYTES, #Type " fits Object.own")

#endif
