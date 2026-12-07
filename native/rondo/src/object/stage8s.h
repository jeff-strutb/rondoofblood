/*
 * stage8s.h: zStage 8's secret route's object kinds (the overlay at sector 0E09, its table at $AAAA), one function for
 * each handler the table names that the stage owns. stage8s.c is the dispatch; a kind is added here and as a case there.
 */
#ifndef RONDO_OBJECT_STAGE8S_H
#define RONDO_OBJECT_STAGE8S_H

#include <stdio.h>
#include <stdlib.h>

#include "object/object.h"

/* A value outside what a routine's table or switch covers: the run stops with a message naming the routine, the value and the limit. */
static inline _Noreturn void stage8s_stop(const char *routine, const char *what, unsigned value, unsigned limit)
{
    fprintf(stderr, "rondo: %s: %s %u is not below %u\n", routine, what, value, limit);
    exit(1);
}

/* stage8s_boss.c */
void stage8s_kind_23(unsigned slot);

/* stage8s_kinds.c */
void stage8s_kind_24(unsigned slot);
void stage8s_kind_25(unsigned slot);
void stage8s_kind_26(unsigned slot);
void stage8s_kind_27(unsigned slot);
void stage8s_kind_28(unsigned slot);
void stage8s_kind_29(unsigned slot);
void stage8s_kind_2a(unsigned slot);
void stage8s_kind_2b(unsigned slot);

#endif
