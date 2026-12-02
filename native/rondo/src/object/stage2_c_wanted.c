/*
 * stage2_c_wanted.c: stand-ins for routines stage 2's slice C calls that another area owns and has not converted yet (PLAN,
 * "Cross-area calls"). Each is weak, as object/wanted.c's are, so the owner's definition replaces it when linked, and each
 * prints its name once to stderr. The declarations are in object/stage2_c.h under "wanted"; the owner deletes its stand-in
 * here when its definition lands. 
 */
#include <stdio.h>

#include "object/stage2_c.h"

#define WEAK __attribute__((weak))

static void said(const char *name, const char *owner)
{
    fprintf(stderr, "rondo: %s is not converted yet (%s): a stand-in answers\n", name, owner);
}

WEAK void draw_tile_script(uint8_t script, uint8_t group)
{
    static unsigned seen;

    if (!seen++)
        said("draw_tile_script", "video, the tile script drawer");
    (void)script;
    (void)group;
}

WEAK void start_debris_burst(unsigned slot, unsigned timer)
{
    static unsigned seen;

    if (!seen++)
        said("start_debris_burst", "object/debris_burst, n-object");
    (void)slot;
    (void)timer;
}
