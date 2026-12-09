/*
 * stage12s.h: zStage 12's secret route's object kinds (the overlay at sector 13F9, its table at $ABAF), one function for
 * each handler the table names that the stage owns. stage12s.c is the dispatch; a kind is added here and as a case there.
 */
#ifndef RONDO_OBJECT_STAGE12S_H
#define RONDO_OBJECT_STAGE12S_H

#include "object/object.h"

#include "object/stage12s_h_own.h"   /* its own state's views: Stage12sBoss, Stage12sCore */

/* stage12s_twins.c */
void stage12s_kind_3f(unsigned slot);
void stage12s_kind_40(unsigned slot);

/* stage12s_boss.c */
void stage12s_kind_3c(unsigned slot);

/* stage12s_kinds.c */
void stage12s_kind_21(unsigned slot);
void stage12s_kind_22(unsigned slot);
void stage12s_kind_24(unsigned slot);
void stage12s_kind_3d(unsigned slot);
void stage12s_kind_3e(unsigned slot);
void stage12s_kind_41(unsigned slot);
void stage12s_kind_42(unsigned slot);

#endif
