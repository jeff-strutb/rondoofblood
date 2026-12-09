/*
 * menu_internal_h_own.h: the own-state views of menu/menu_internal.h (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_MENU_MENU_INTERNAL_H_OWN_H
#define RONDO_MENU_MENU_INTERNAL_H_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* A cursor object's own state: the cursor value (on the name page, the grid column), whether it is on its way (CURSOR_MOVING),
   the place it is sent to (X, Y) and the name page's grid row. */
typedef OBJECT_OWN_VIEW {
    uint8_t value;
    uint8_t on_its_way;
    uint8_t target_x;
    uint8_t target_y;
    uint8_t row;
} MenuCursor;
OBJECT_OWN_FITS(MenuCursor);

/* A scene object's own state. The frames it counts (its slide, hold or wait; the record names it the life timer). The character
   page's objects (file_menu.c, file_pages.c): the character picture's start argument as last shown, and the flash beside it (0 at
   rest, 2 to start its list afresh, 1 to go on). The glyph objects (scene object kind 1, glyph_objects.c), which the title's
   script places (attract.c, ending.c, cutscene.c): the string it writes, the wait before its glide (one frame count), and the count of glyphs written and then of the glide's steps. */
typedef OBJECT_OWN_VIEW {
    uint8_t timer;
    uint8_t portrait_shown;
    uint8_t flash_state;
    uint8_t glyph_string;
    uint16_t glyph_wait;                /* the frames left before the glide (columns 1 and 2) */
    uint8_t glyph_count;
    bool list_holds;                    /* a list-playing object (kind 2 of the cutscenes and the ending): its list's end leaves it where it is (the script's list number had bit 7) */
} SceneObjectOwn;
OBJECT_OWN_FITS(SceneObjectOwn);

#endif
