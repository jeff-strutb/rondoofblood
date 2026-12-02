/*
 * stage5_wanted.c: stand-ins for routines zStage 5's kinds call that another file of the stage has not converted yet
 * (PLAN, "Cross-area calls"). Each is weak, so the owner's definition replaces it when linked, and each prints its name once
 * to stderr. The declarations are in object/stage5.h under "wanted"; the owner deletes its stand-in here when its definition
 * lands.
 */
#include <stdio.h>

#include "object/stage5.h"

#define WEAK __attribute__((weak))

WEAK void stage5_exit_when_door_hit(unsigned slot)
{
    static unsigned seen;

    if (!seen++)
        fprintf(stderr, "rondo: stage5_exit_when_door_hit is not converted yet (stage05_objects_a): a stand-in answers\n");
    (void)slot;
}
