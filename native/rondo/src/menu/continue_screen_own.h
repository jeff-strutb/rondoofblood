/*
 * continue_screen_own.h: the own-state view of menu/continue_screen.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_MENU_CONTINUE_SCREEN_OWN_H
#define RONDO_MENU_CONTINUE_SCREEN_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* The objects' own state: a letter's count (steps it has written or turned, or, for Richter's, waits left); object 0's, the
   screen's: the fade's steps left, and its timer in frames and in rounds; the cursor's step in the blink. */
typedef OBJECT_OWN_VIEW {
    uint8_t letter_count;               /* the letters' objects (0 to 7) */
    uint8_t fade_count;                 /* object 0 only, once the message is done */
    uint8_t blink_step;                 /* the cursor's object only */
    uint16_t screen_frames;             /* the screen's timer in frames (the original's frame and round counters, columns 1 and 2) */
} ContinueObject;
OBJECT_OWN_FITS(ContinueObject);

#endif
