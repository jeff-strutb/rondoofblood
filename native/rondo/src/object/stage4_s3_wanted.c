/*
 * stage4_s3_wanted.c: stand-ins for the routines slice 4 of stage 4 owns and has not converted yet. Each prints its name once on
 * stderr and does nothing; the owner defines the routine in its own file and deletes the stand-in here.
 */
#include <stdio.h>

#include "object/stage4_s3.h"

#define WEAK __attribute__((weak))

static void said(const char *name, const char *owner)
{
    fprintf(stderr, "rondo: %s is not converted yet (owner: %s): a stand-in does nothing\n", name, owner);
}

WEAK void stage4_bat_swoop(unsigned slot)
{
    static unsigned seen;

    if (!seen++)
        said("stage4_bat_swoop", "stage 4 slice 4");
    (void)slot;
}

WEAK void stage4_fall_burst_at_line(unsigned slot)
{
    static unsigned seen;

    if (!seen++)
        said("stage4_fall_burst_at_line", "stage 4 slice 4");
    (void)slot;
}
