/*
 * stage5s.h: zStage 5's secret route's object kinds (the overlay at sector 09E9, its table at $AB3A), one function for
 * each handler the table names that the stage owns. stage5s.c is the dispatch; a kind is added here and as a case there.
 */
#ifndef RONDO_OBJECT_STAGE5S_H
#define RONDO_OBJECT_STAGE5S_H

#include "object/object.h"

/* stage5s_boss.c */
void stage5s_kind_21(unsigned slot);
/* stage5s_kinds.c */
void stage5s_kind_22(unsigned slot);
void stage5s_kind_23(unsigned slot);
void stage5s_kind_24(unsigned slot);
void stage5s_kind_25(unsigned slot);
void stage5s_kind_26(unsigned slot);
void stage5s_kind_27(unsigned slot);
void stage5s_kind_28(unsigned slot);
void stage5s_kind_29(unsigned slot);
void stage5s_kind_2a(unsigned slot);
void stage5s_kind_2b(unsigned slot);
void stage5s_kind_2c(unsigned slot);
void stage5s_kind_2d(unsigned slot);
void stage5s_kind_2e(unsigned slot);
void stage5s_kind_2f(unsigned slot);
void stage5s_kind_30(unsigned slot);

#endif
