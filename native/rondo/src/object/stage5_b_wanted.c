/*
 * stage5_b_wanted.c: stand-ins for the routines of zStage 5's piece B kinds ($26, $28, $2A, $2B, $2C, $2E) that other record
 * files of the stage own and that are not converted yet (PLAN, "Cross-area calls"). Each is weak, so the owner's definition
 * replaces it when linked, and each prints its name once to stderr and does nothing; the owner deletes its stand-in here
 * when its definition lands. The declarations are in object/stage5_b1.h and object/stage5_b2.h under "wanted".
 */
#include <stdio.h>

#include "object/stage5_b1.h"
#include "object/stage5_b2.h"

#define WEAK __attribute__((weak))

static void said(const char *name)
{
    fprintf(stderr, "rondo: %s is not converted yet (stage 5's piece B calls it): a stand-in answers\n", name);
}

WEAK void stage5_count_both_pairs(unsigned slot)
{
    static unsigned seen;

    if (!seen++)
        said("stage5_count_both_pairs");
    (void)slot;
}

WEAK void stage5_countdown_next_step_b(unsigned slot)
{
    static unsigned seen;

    if (!seen++)
        said("stage5_countdown_next_step_b");
    (void)slot;
}

WEAK void stage5_enter_state_four_on_flag(unsigned slot)
{
    static unsigned seen;

    if (!seen++)
        said("stage5_enter_state_four_on_flag");
    (void)slot;
}

WEAK bool stage5_touches_player_mark(unsigned slot)
{
    static unsigned seen;

    if (!seen++)
        said("stage5_touches_player_mark");
    (void)slot;
    return 0;
}

