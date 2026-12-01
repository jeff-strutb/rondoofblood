/*
 * standins.c: stand-ins for routines another area owns and has not converted yet (PLAN, "Cross-area calls"). Each is
 * weak, so the owner's definition replaces it when it is linked, and prints its name once to stderr. The declarations
 * are in the header of the area that is to define them.
 */
#include <stdio.h>

#include "system/overlay.h"
#include "system/wait.h"

#define WEAK __attribute__((weak))

static void said(const char *name, const char *owner)
{
    fprintf(stderr, "rondo: %s is not converted yet (%s): a stand-in answers\n", name, owner);
}

WEAK const Overlay *scene_overlay_entries(uint8_t scene)
{
    static unsigned seen;

    if (!seen++)
        said("scene_overlay_entries", "menu/, n-front");
    (void)scene;
    return 0;
}

WEAK WaitRun scene_overlay_call(uint8_t scene, unsigned offset)
{
    static unsigned seen;

    if (!seen++)
        said("scene_overlay_call", "menu/, n-front");
    (void)scene;
    (void)offset;
    return WAIT_DONE;
}

WEAK WaitRun stage_enter(void)
{
    static unsigned seen;

    if (!seen++)
        said("StageEnter", "system/stage_load.c, stage 6");
    return WAIT_DONE;
}
