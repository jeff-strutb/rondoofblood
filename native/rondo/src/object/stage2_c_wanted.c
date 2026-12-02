/*
 * stage2_c_wanted.c: stand-ins for routines stage 2's slice C calls that another area owns and has not converted yet (PLAN,
 * "Cross-area calls"). Each is weak, as object/wanted.c's are, so the owner's definition replaces it when linked, and each
 * prints its name once to stderr. The declarations are in object/stage2_c.h under "wanted"; the owner deletes its stand-in
 * here when its definition lands. (start_debris_burst's is in player/wanted_standins.c.)
 */
#include <stdio.h>

#include "object/stage2_c.h"

#define WEAK __attribute__((weak))

static void said(const char *name, const char *owner)
{
    fprintf(stderr, "rondo: %s is not converted yet (%s): a stand-in answers\n", name, owner);
}

WEAK void stage2_fall_and_clear_below(unsigned slot)
{
    static unsigned seen;

    if (!seen++)
        said("stage2_fall_and_clear_below", "object/stage2, stage 2 slice B");
    (void)slot;
}

WEAK void stage2_random_timer10(unsigned slot)
{
    static unsigned seen;

    if (!seen++)
        said("stage2_random_timer10", "object/stage2, stage 2 slice B");
    (void)slot;
}

WEAK void stage2_spawn_point_from_tables(unsigned slot)
{
    static unsigned seen;

    if (!seen++)
        said("stage2_spawn_point_from_tables", "object/stage2, stage 2 slice B");
    (void)slot;
}

WEAK void draw_tile_script(uint8_t script, uint8_t group)
{
    static unsigned seen;

    if (!seen++)
        said("draw_tile_script", "video, the tile script drawer");
    (void)script;
    (void)group;
}
