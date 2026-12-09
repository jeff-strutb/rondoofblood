/*
 * object_own.h: a kind's typed view of its object's own state (Object.own). A kind declares its view as an OBJECT_OWN_VIEW
 * struct whose fields stand at their bytes of the block (byte 0 to byte 12), padded with plain unused arrays to reach a byte, each
 * field checked by OBJECT_OWN_PLACE, with a value the original split over two columns kept as one native field at the first
 * column's place; then reads and writes its state only through OBJECT_OWN. Another kind that sets this kind's state (its
 * spawner) uses the same view.
 *
 * Every view is a member of Object.own's union (object/object_own_views.h; each view in the _own.h beside the file that uses it), so
 * a pointer to the union converted to a view's type points to that member (C11 6.7.2.1) and a view reads what another kind's view
 * wrote at the same bytes (6.5.2.3): the hit tests' places (object.h ObjectHitOwn) are shared by every kind. A view is a plain
 * struct; the few whose 16-bit fields stand at the original's odd column places are declared under #pragma pack(push, 1), and
 * OBJECT_OWN_PLACE checks every place.
 */
#ifndef RONDO_OBJECT_OWN_H
#define RONDO_OBJECT_OWN_H

#include <stddef.h>
#include <stdint.h>


/* The kind's own state: the original's thirteen columns $34B8 to $38D8. */
#define OBJECT_OWN_BYTES 13

/* A view: a struct of the union (object_own_views.h). */
#define OBJECT_OWN_VIEW struct

/* The view `Type` of object `o`'s own state; `const Type` for a const object. */
#define OBJECT_OWN(Type, o) ((Type *)&(o)->own)

/* Checks a view fits the own state. */
#define OBJECT_OWN_FITS(Type) _Static_assert(sizeof(Type) <= OBJECT_OWN_BYTES, #Type " fits Object.own")

/* Checks that a view's field stands at byte `place` of the own state (counted from 0). */
#define OBJECT_OWN_PLACE(Type, field, place) \
    _Static_assert(offsetof(Type, field) == (place), #Type "." #field " stands at byte " #place " of Object.own")

/* A 24-bit value the original kept in three columns, low byte first: a view keeps it as those three bytes (a bit-field's place
   and size are the compiler's to choose), read and written whole through these. */
static inline uint32_t object_own_24(const uint8_t bytes[3])
{
    return (uint32_t)bytes[0] | (uint32_t)bytes[1] << 8 | (uint32_t)bytes[2] << 16;
}

/* The same three bytes as a signed value, -$800000 to $7FFFFF. */
static inline int32_t object_own_24_signed(const uint8_t bytes[3])
{
    return (int32_t)(object_own_24(bytes) ^ 0x800000u) - 0x800000;
}

/* Writes the low 24 bits of `value` (a signed value as its two's complement bits: the three bytes wrap as the original's did). */
static inline void object_own_24_set(uint8_t bytes[3], uint32_t value)
{
    bytes[0] = (uint8_t)value;
    bytes[1] = (uint8_t)(value >> 8);
    bytes[2] = (uint8_t)(value >> 16);
}

#endif
