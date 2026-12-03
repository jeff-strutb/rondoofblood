/*
 * stage11.h: stage 11's object kinds, one function for each handler its table (the objects' overlay at sector 1179, the table at
 * $AB77, kinds $01 to $40) names that the stage owns. stage11.c is the dispatch; a kind is added here and as a case there.
 */
#ifndef RONDO_OBJECT_STAGE11_H
#define RONDO_OBJECT_STAGE11_H

#include <stdbool.h>

#include "object/object.h"

/* The stage 11 overlay's objects: its tables and its dispatch by kind. Give it to objects_stage_set. */
extern const ObjectStage stage11_objects;

/* @routine 1179:90B StartDebrisBurst (object/debris_burst.c; the same bytes as the other overlays') */
void start_debris_burst(unsigned slot, unsigned timer);

/* stage11_misc.c */
void stage11_kind_20(unsigned slot);
void stage11_kind_2c(unsigned slot);
void stage11_kind_2d(unsigned slot);
void stage11_kind_2e(unsigned slot);
void stage11_kind_36(unsigned slot);
void stage11_kind_37(unsigned slot);
void stage11_kind_39(unsigned slot);
void stage11_kind_3b(unsigned slot);
void stage11_kind_3f(unsigned slot);
void stage11_kind_40(unsigned slot);

/* stage11_things.c */
void stage11_kind_27(unsigned slot);
void stage11_kind_2a(unsigned slot);
void stage11_kind_30(unsigned slot);
void stage11_kind_3d(unsigned slot);

/* stage11_bat.c */
void stage11_kind_23(unsigned slot);
void stage11_kind_24(unsigned slot);

#endif
