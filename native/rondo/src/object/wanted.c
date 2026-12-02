/*
 * wanted.c: stand-ins for routines the object system calls that another area owns and has not converted yet (PLAN,
 * "Cross-area calls"). Each is weak, as system/standins.c's are, so the owner's definition replaces it when linked, and
 * each prints its name once to stderr. The declarations are in object/object.h under "wanted".
 */
#include <stdio.h>

#include "object/object.h"

#define WEAK __attribute__((weak))

static void said(const char *name, const char *owner)
{
    fprintf(stderr, "rondo: %s is not converted yet (%s): a stand-in answers\n", name, owner);
}

WEAK bool score_add_word(uint16_t points)
{
    static unsigned seen;

    if (!seen++)
        said("score_add_word", "system/progress, n-kernel");
    (void)points;
    return false;
}

WEAK void give_extra_life(void)
{
    static unsigned seen;

    if (!seen++)
        said("give_extra_life", "system/stock, n-kernel");
}

WEAK bool record_object_event(unsigned slot)
{
    static unsigned seen;

    if (!seen++)
        said("record_object_event", "system/progress, n-kernel");
    (void)slot;
    return false;
}

WEAK void record_event(uint8_t event)
{
    static unsigned seen;

    if (!seen++)
        said("record_event", "system/progress, n-kernel");
    (void)event;
}

WEAK void stage_spawn_rows_34(void)
{
    static unsigned seen;

    if (!seen++)
        said("stage_spawn_rows_34", "system/stage, n-kernel");
}

WEAK void draw_tile_script(uint8_t item, uint8_t group)
{
    static unsigned seen;

    if (!seen++)
        said("draw_tile_script", "system/tile_script, core");
    (void)item;
    (void)group;
}

WEAK void expand_stage_lists_e(void)
{
    static unsigned seen;

    if (!seen++)
        said("expand_stage_lists_e", "system/stage_start, core");
}
