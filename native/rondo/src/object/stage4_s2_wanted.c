/*
 * stage4_s2_wanted.c: stand-ins for routines stage 4's second slice calls that another file of the slice has not converted yet
 * (PLAN, "Cross-area calls"). Each is weak, so the owner's definition replaces it when linked, and each prints its name once to
 * stderr; the owner deletes its stand-in here when its definition lands.
 */
#include <stdio.h>

#include "object/stage4_s2.h"

#define WEAK __attribute__((weak))

WEAK void stage4_swing_around_next_and_sound(unsigned slot)
{
    static unsigned seen;

    if (!seen++)
        fprintf(stderr, "rondo: stage4_swing_around_next_and_sound is not converted yet (stage04_objects_d): a stand-in answers\n");
    (void)slot;
}
