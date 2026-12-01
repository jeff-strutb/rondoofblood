/*
 * hud_wanted.c: stand-ins for what the HUD and the demo need from the areas that own them (hud.h, "wanted"). Each is weak,
 * so the owner's definition replaces it when it is linked, and prints its name once to stderr.
 */
#include <stdio.h>

#include "hud/hud.h"

#define WEAK __attribute__((weak))

WEAK WaitRun stage_gauge_frame(void)
{
    static unsigned seen;

    if (!seen++)
        fprintf(stderr, "rondo: stage_gauge_frame is not converted yet (core, the gauge): a stand-in answers\n");
    return WAIT_DONE;
}

WEAK void pad_override(unsigned pad, uint8_t held, uint8_t pressed)
{
    static unsigned seen;

    (void)pad;
    (void)held;
    (void)pressed;
    if (!seen++)
        fprintf(stderr, "rondo: pad_override is not converted yet (core, pad.c): a stand-in answers\n");
}
