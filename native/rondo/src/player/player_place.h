/*
 * player_place.h: moves of an object's place on the screen, whole.
 *
 * An object's X (and Y) is 16.8: bits 8 to 23 the pixel (its low byte, then the screen it lies on), bits 0 to 7 the fraction.
 * The original moved the pixel's low byte alone with a byte INC, DEC or ADD: the byte wrapped with no carry into the screen, and
 * the fraction stayed. That is a move of the 16-bit place on the screen (the low byte and the fraction: the position's low 16 bits)
 * by whole pixels, wrapping in those 16 bits, with the screen number above it untouched. These do it as that one 16-bit add.
 */
#ifndef RONDO_PLAYER_PLACE_H
#define RONDO_PLAYER_PLACE_H

#include <stdint.h>

#include "object/object.h"

/* Moves the place on the screen along X by `pixels` (any int: only its low eight bits matter, as the byte's did). */
static inline void player_place_x_add(Object *o, int pixels)
{
    o->x = (o->x & ~0xFFFFu) | (uint16_t)(o->x + ((uint32_t)(unsigned)pixels << 8));
}

/* The same along Y. */
static inline void player_place_y_add(Object *o, int pixels)
{
    o->y = (o->y & ~0xFFFFu) | (uint16_t)(o->y + ((uint32_t)(unsigned)pixels << 8));
}

/* Sets the pixel's low byte of the place to `pixel`, the fraction and the screen number as they are: the move that makes it so. Used
   where the original copied or computed a low byte into a place whose other bytes are live or not known to be anything in particular
   (each use is recorded in scratchpad/native_bytes_player.md). */
static inline void player_place_x_to(Object *o, uint8_t pixel)
{
    player_place_x_add(o, (int)pixel - (int)object_px_x_in_screen(o));
}

static inline void player_place_y_to(Object *o, uint8_t pixel)
{
    player_place_y_add(o, (int)pixel - (int)object_px_y_in_screen(o));
}

#endif
