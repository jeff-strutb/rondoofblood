/*
 * stage7s.h: zStage 7's secret route's object kinds (the overlay at sector 0CA9, its table at $AB9D), one function for
 * each handler the table names that the stage owns. stage7s.c is the dispatch; a kind is added here and as a case there.
 */
#ifndef RONDO_OBJECT_STAGE7S_H
#define RONDO_OBJECT_STAGE7S_H

#include "object/object.h"

#include "object/stage7s_h_own.h"   /* its own state's views: Stage7sNumbered, Stage7sOrbiter */

/* stage7s_boss.c */
void stage7s_kind_24(unsigned slot);
/* stage7s_kinds.c */
void stage7s_kind_21(unsigned slot);
void stage7s_kind_22(unsigned slot);
void stage7s_kind_23(unsigned slot);
void stage7s_kind_25(unsigned slot);
void stage7s_kind_26(unsigned slot);
void stage7s_kind_27(unsigned slot);
void stage7s_kind_28(unsigned slot);
void stage7s_kind_29(unsigned slot);
void stage7s_kind_2a(unsigned slot);
void stage7s_kind_2b(unsigned slot);
void stage7s_kind_2c(unsigned slot);
void stage7s_kind_2d(unsigned slot);

#endif
