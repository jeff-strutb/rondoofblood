/*
 * stage9s.h: zStage 9's secret route's object kinds (the overlay at sector 0F69, its table at $AA35), one function for
 * each handler the table names that the stage owns. stage9s.c is the dispatch; a kind is added here and as a case there.
 */
#ifndef RONDO_OBJECT_STAGE9S_H
#define RONDO_OBJECT_STAGE9S_H

#include "object/object.h"

/* The boss's own state (kind $28, in slot $50); the flyer (kind $27) sets may_leap as it dies. */
#define STAGE9S_BOSS_SLOT 0x50u
#include "object/stage9s_h_own.h"   /* its own state's view: Stage9sBoss */

/* stage9s_boss.c */
void stage9s_kind_28(unsigned slot);

/* stage9s_flyer.c */
void stage9s_kind_27(unsigned slot);

/* stage9s_kinds.c */
void stage9s_kind_21(unsigned slot);
void stage9s_kind_24(unsigned slot);
void stage9s_kind_25(unsigned slot);
void stage9s_kind_26(unsigned slot);
void stage9s_kind_29(unsigned slot);
void stage9s_kind_2a(unsigned slot);
void stage9s_kind_2b(unsigned slot);
void stage9s_kind_2c(unsigned slot);
void stage9s_kind_31(unsigned slot);
void stage9s_kind_2d(unsigned slot);
void stage9s_kind_2e(unsigned slot);
void stage9s_kind_2f(unsigned slot);
void stage9s_kind_30(unsigned slot);

#endif
