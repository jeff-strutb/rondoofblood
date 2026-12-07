/*
 * object_own.h: a kind's typed view of its object's own state (Object.own). A kind declares its view as an OBJECT_OWN_VIEW
 * struct whose fields stand at their bytes of the block (byte 0 to byte 12), padded with plain unused arrays to reach a byte, each
 * field checked by OBJECT_OWN_PLACE, with a value the original split over two columns kept as one native field at the first
 * column's place; then reads and writes its state only through OBJECT_OWN. Another kind that sets this kind's state (its
 * spawner) uses the same view.
 */
#ifndef RONDO_OBJECT_OWN_H
#define RONDO_OBJECT_OWN_H

#include <stddef.h>
#include <stdint.h>

#include "system/state.h"

/* A view: its fields lie at their places with no padding of the compiler's. */
#define OBJECT_OWN_VIEW struct __attribute__((packed))

/* The view `Type` of object `o`'s own state. */
#define OBJECT_OWN(Type, o) ((Type *)(o)->own)

/* Checks a view fits the own state. */
#define OBJECT_OWN_FITS(Type) _Static_assert(sizeof(Type) <= OBJECT_OWN_BYTES, #Type " fits Object.own")

/* Checks that a view's field stands at byte `place` of the own state (counted from 0). */
#define OBJECT_OWN_PLACE(Type, field, place) \
    _Static_assert(offsetof(Type, field) == (place), #Type "." #field " stands at byte " #place " of Object.own")

#endif
