/*
 * fault.c: the game's answer to a value its code never makes (fault.h).
 */
#include <stdio.h>
#include <stdlib.h>

#include "system/fault.h"

#ifndef RONDO_STOP_ON_FAULT
#define REPORTED_MAX 64u                /* the places remembered as reported; past them every fault is written */

static const char *reported[REPORTED_MAX];
static unsigned reported_count;

/* Whether `where` has been written before (the place is a string literal: one address a routine). Remembers it if not. */
static int seen_before(const char *where)
{
    for (unsigned i = 0; i < reported_count; i++)
        if (reported[i] == where)
            return 1;
    if (reported_count < REPORTED_MAX)
        reported[reported_count++] = where;
    return 0;
}
#endif

void fault(const char *where, const char *what, unsigned value, unsigned limit)
{
#ifdef RONDO_STOP_ON_FAULT
    fprintf(stderr, "rondo: fault in %s: %s %u, the bound is %u\n", where, what, value, limit);
    exit(EXIT_FAILURE);
#else
    if (!seen_before(where))
        fprintf(stderr, "rondo: fault in %s: %s %u, the bound is %u (the game goes on)\n", where, what, value, limit);
#endif
}

unsigned fault_index(const char *where, const char *what, unsigned index, unsigned count)
{
    if (index < count)
        return index;
    fault(where, what, index, count);
    return 0;
}

_Noreturn void fault_fatal(const char *where, const char *message)
{
    fprintf(stderr, "rondo: %s: %s\n", where, message);
    exit(EXIT_FAILURE);
}
