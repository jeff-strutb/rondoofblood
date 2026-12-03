/*
 * stage10.h: stage 10's object kinds, one function for each handler its table (the objects' overlay at sector 1019, the table at
 * $AB77) names that the stage owns. stage10.c is the dispatch; a kind is added here and as a case there.
 */
#ifndef RONDO_OBJECT_STAGE10_H
#define RONDO_OBJECT_STAGE10_H

#include <stdbool.h>

#include "object/object.h"

/* stage10_kinds.c */
void stage10_kind_20(unsigned slot);
void stage10_kind_26(unsigned slot);
void stage10_kind_29(unsigned slot);
void stage10_kind_2b(unsigned slot);
void stage10_kind_35(unsigned slot);
void stage10_kind_46(unsigned slot);
void stage10_kind_47(unsigned slot);
void stage10_kind_2a(unsigned slot);
void stage10_kind_3b(unsigned slot);

/* @routine 1019:90B StartDebrisBurst (object/debris_burst.c) */
void start_debris_burst(unsigned slot, unsigned timer);

#endif
