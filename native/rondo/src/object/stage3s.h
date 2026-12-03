/*
 * stage3s.h: zStage 3's secret route's object kinds (the overlay at sector 0729, its table at $AB3A), one function for
 * each handler the table names that the stage owns. stage3s.c is the dispatch; a kind is added here and as a case there.
 */
#ifndef RONDO_OBJECT_STAGE3S_H
#define RONDO_OBJECT_STAGE3S_H

#include "object/object.h"

/* stage3s_kinds.c */
void stage3s_kind_21(unsigned slot);
void stage3s_kind_27(unsigned slot);
void stage3s_kind_28(unsigned slot);
void stage3s_kind_29(unsigned slot);
void stage3s_kind_2a(unsigned slot);
void stage3s_kind_2b(unsigned slot);
void stage3s_kind_2c(unsigned slot);
void stage3s_kind_2d(unsigned slot);
void stage3s_kind_2e(unsigned slot);
/* stage3s_chain.c: the boss chain */
void stage3s_kind_24(unsigned slot);
void stage3s_kind_25(unsigned slot);
void stage3s_kind_26(unsigned slot);

/* @routine 072A:10B (the overlay's copy of the core's 025A:10B StartDebrisBurst, byte for byte): the burst of debris at `slot`. */
void start_debris_burst(unsigned slot, unsigned timer);

#endif
