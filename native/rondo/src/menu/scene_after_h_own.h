/*
 * scene_after_h_own.h: the own-state view of menu/scene_after.h (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_MENU_SCENE_AFTER_H_OWN_H
#define RONDO_MENU_SCENE_AFTER_H_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* The objects' own state: a spawn cycle's step and the text object's line (the first place, where the frames a slide moves, a
   cycle waits or a sparkle waits are SCENE_TIMER); a frame-list object's list (and a list cycle's current list) or a spawn cycle's
   wait in frames; the spawn cycle's place in the cycle of slots; the text object's glyph written and wait. */
typedef OBJECT_OWN_VIEW {
    union {
        uint8_t cycle_step;
        uint8_t text_line;
    };
    union {
        uint8_t list;
        uint8_t cycle_wait;
    };
    uint8_t cycle_phase;
    uint8_t text_glyph;
    uint8_t text_wait;
} AfterObject;
OBJECT_OWN_FITS(AfterObject);

#endif
