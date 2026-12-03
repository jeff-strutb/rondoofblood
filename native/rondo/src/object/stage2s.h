/*
 * stage2s.h: zStage 2's secret route's object kinds (the overlay at sector 05C9, its table at $AB3A), one function for
 * each handler the table names that the stage owns. stage2s.c is the dispatch; a kind is added here and as a case there.
 */
#ifndef RONDO_OBJECT_STAGE2S_H
#define RONDO_OBJECT_STAGE2S_H

#include "object/object.h"

/* stage2s_kinds.c */
void stage2s_kind_20(unsigned slot);
void stage2s_kind_21(unsigned slot);
void stage2s_kind_25(unsigned slot);
/* stage2s_boss.c */
void stage2s_kind_24(unsigned slot);
void stage2s_kind_26(unsigned slot);
void stage2s_kind_27(unsigned slot);
void stage2s_kind_28(unsigned slot);
void stage2s_kind_29(unsigned slot);

#endif
