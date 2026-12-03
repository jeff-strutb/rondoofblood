/*
 * stage12.h: stage 12's object kinds, one function for each handler its table (the objects' overlay at sector 12D9, the table at
 * $ABAF) names that the stage owns. stage12.c is the dispatch; a kind is added here and as a case there.
 */
#ifndef RONDO_OBJECT_STAGE12_H
#define RONDO_OBJECT_STAGE12_H

#include "object/object.h"

/* stage12_kinds.c */
void stage12_kind_22(unsigned slot);
void stage12_kind_26(unsigned slot);
void stage12_kind_2b(unsigned slot);
void stage12_kind_32(unsigned slot);
void stage12_kind_33(unsigned slot);
void stage12_kind_36(unsigned slot);
void stage12_kind_39(unsigned slot);
void stage12_kind_3a(unsigned slot);
void stage12_kind_3b(unsigned slot);

/* stage12_flyers.c */
void stage12_kind_29(unsigned slot);
void stage12_kind_2e(unsigned slot);
void stage12_kind_30(unsigned slot);

#endif
