/*
 * stage5_stop.h: the stop for a state, substate or kind the original has no table entry for. The original's jump tables
 * hold one address per value and a value past the end would run bytes that are not code, so the native code stops the
 * run, naming the routine, the value and the table's size (the form of object_play_list in object.c).
 */
#ifndef RONDO_OBJECT_STAGE5_STOP_H
#define RONDO_OBJECT_STAGE5_STOP_H

#include <stdio.h>
#include <stdlib.h>

static inline void stage5_stop(const char *routine, const char *what, unsigned value, unsigned entries)
{
    fprintf(stderr, "rondo: %s: %s %u is past its table of %u entries\n", routine, what, value, entries);
    exit(1);
}

#endif
