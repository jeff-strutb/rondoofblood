/*
 * stage10s.h: zStage 10's secret route's object kinds (the overlay at sector 10C9, its table at $AB4A), one function for
 * each handler the table names that the stage owns. stage10s.c is the dispatch; a kind is added here and as a case there.
 */
#ifndef RONDO_OBJECT_STAGE10S_H
#define RONDO_OBJECT_STAGE10S_H

#include "object/object.h"

#include "object/stage10s_h_own.h"   /* its own state's view: Stage10sRiser */

/* stage10s_boss.c */
void stage10s_kind_25(unsigned slot);

/* stage10s_kinds.c */
void stage10s_kind_21(unsigned slot);
void stage10s_kind_23(unsigned slot);
void stage10s_kind_24(unsigned slot);
void stage10s_kind_26(unsigned slot);
void stage10s_kind_27(unsigned slot);
void stage10s_kind_28(unsigned slot);
void stage10s_kind_2b(unsigned slot);
void stage10s_kind_2c(unsigned slot);
void stage10s_kind_2d(unsigned slot);
void stage10s_kind_2e(unsigned slot);
void stage10s_kind_2f(unsigned slot);
void stage10s_kind_30(unsigned slot);

#endif
