/*
 * stage14s.h: stage 14's secret route's object kinds, one function for each handler the dispatch table names that the stage owns.
 * stage14s.c is the dispatch; a kind is added here and as a case there.
 */
#ifndef RONDO_OBJECT_STAGE14S_H
#define RONDO_OBJECT_STAGE14S_H

#include "object/object.h"

/* The boss's own state (kind $21 in slot $10); its head helper (kind $23) counts itself in by turning `second_head` over. */
#define STAGE14S_BOSS_SLOT 0x10u
#include "object/stage14s_h_own.h"   /* its own state's views: Stage14sBoss, Stage14sArm */

/* stage14s_boss.c */
void stage14s_kind_21(unsigned slot);

/* stage14s_kinds.c */
void stage14s_kind_22(unsigned slot);
void stage14s_kind_23(unsigned slot);
void stage14s_kind_24(unsigned slot);
void stage14s_kind_25(unsigned slot);
void stage14s_kind_26(unsigned slot);
void stage14s_kind_27(unsigned slot);
void stage14s_kind_28(unsigned slot);
void stage14s_kind_2b(unsigned slot);
void stage14s_kind_2c(unsigned slot);

#endif
