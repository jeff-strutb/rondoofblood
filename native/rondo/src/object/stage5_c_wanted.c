/*
 * stage5_c_wanted.c: stand-in for the one routine of zStage 5's piece C that another record file of the stage owns and that
 * is not converted yet (PLAN, "Cross-area calls"). It is weak, so the owner's definition replaces it when linked; it prints
 * its name once to stderr and does nothing. The owner deletes it here when its definition lands.
 */
#include <stdio.h>

#include "object/stage5_c.h"

#define WEAK __attribute__((weak))

WEAK void stage5_spark_of_row(unsigned slot, unsigned row)
{
    static unsigned seen;

    if (!seen++)
        fprintf(stderr, "rondo: stage5_spark_of_row is not converted yet (stage05_objects_a): a stand-in answers\n");
    (void)slot;
    (void)row;
}
