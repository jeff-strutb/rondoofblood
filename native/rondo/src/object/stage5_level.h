/*
 * stage5_level.h: a position in the level as the original's two bytes (the screen and the pixel within it), read by name.
 * The original adds an object's pixel to the scroll's low byte and screen byte with the carry between them, then tests the two
 * bytes of the sum separately (a page compared, then the byte within the page); a test on the whole sum is not the same, so the
 * parts are named here and the sum is one 16-bit add.
 */
#ifndef RONDO_OBJECT_STAGE5_LEVEL_H
#define RONDO_OBJECT_STAGE5_LEVEL_H

#include "object/object.h"

/* The object's place in the level: its pixel plus the scroll's (the screen byte wraps, as the original's byte add does). */
static inline uint16_t level_x_of(const Object *o) { return (uint16_t)(object_px_x(o) + scroll_level_x(0)); }

#endif
