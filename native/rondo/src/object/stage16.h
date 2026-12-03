/*
 * stage16.h: stage 16's object kinds, one function for each handler its table (the objects' overlay at sector 18D9, the table at
 * $AAD5) names that the stage owns. stage16.c is the dispatch; a kind is added here and as a case there.
 */
#ifndef RONDO_OBJECT_STAGE16_H
#define RONDO_OBJECT_STAGE16_H

#include "object/object.h"

/* stage16_kinds.c */
void stage16_kind_22(unsigned slot);
void stage16_kind_25(unsigned slot);
void stage16_kind_26(unsigned slot);
void stage16_kind_27(unsigned slot);
void stage16_kind_28(unsigned slot);
void stage16_kind_29(unsigned slot);
void stage16_kind_2a(unsigned slot);
void stage16_kind_2c(unsigned slot);
void stage16_kind_2d(unsigned slot);
void stage16_kind_2e(unsigned slot);
void stage16_kind_2f(unsigned slot);
void stage16_kind_32(unsigned slot);

/* stage16_shade.c */
void stage16_kind_2b(unsigned slot);

#endif
