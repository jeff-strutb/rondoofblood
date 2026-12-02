/*
 * stage4_s2_wanted.c: stand-ins for the routines slice 1 of stage 4 owns and slice 2 calls. Each prints its name once on stderr and
 * does nothing; the owner defines the routine in its own file and deletes the stand-in here.
 */
#include <stdio.h>

#include "object/stage4_s2.h"

#define WEAK __attribute__((weak))

WEAK bool stage4_bounce_off_walls_high(unsigned slot, uint8_t flip_mask)
{
    static unsigned seen;

    if (!seen++)
        fprintf(stderr, "rondo: stage4_bounce_off_walls_high is not converted yet (owner: stage 4 slice 1): a stand-in does nothing\n");
    (void)slot;
    (void)flip_mask;
    return false;
}
