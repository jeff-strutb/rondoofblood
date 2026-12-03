/*
 * stage11_more.h: the stage 11 objects' overlay (sector 1179) kinds written in stage11_flyer.c, stage11_bank4.c, stage11_more.c,
 * stage11_more_walker.c and stage11_more_boss.c. stage11.c is the dispatch; each kind here is one case there.
 */
#ifndef RONDO_OBJECT_STAGE11_MORE_H
#define RONDO_OBJECT_STAGE11_MORE_H

#include "object/object.h"

/* stage11_flyer.c */
void stage11_kind_25(unsigned slot);
/* @routine 117C:609 FlashFallAnimateThenRemove: the flyer's state 9, and the leaper's state 3 (the bank four's table names it) */
void stage11_flash_fall_then_remove(unsigned slot);

/* @routine 117C:3D8 LandOnRowThenDebris117C: on the row $D0 to $DF of its Y low byte, sound $23 and a debris burst at its place (stage11_flyer.c) */
void stage11_land_on_row_then_debris(unsigned slot);

/* stage11_bank4.c: the two kinds that run in the stage's bank four */
void stage11_kind_26(unsigned slot);
void stage11_kind_28(unsigned slot);

/* stage11_more.c */
void stage11_kind_29(unsigned slot);
void stage11_kind_32(unsigned slot);
void stage11_kind_33(unsigned slot);
void stage11_kind_35(unsigned slot);
void stage11_kind_38(unsigned slot);
void stage11_kind_3a(unsigned slot);
void stage11_kind_3c(unsigned slot);
void stage11_kind_3e(unsigned slot);

/* stage11_more_walker.c */
void stage11_kind_2b(unsigned slot);

/* stage11_more_boss.c */
void stage11_kind_2f(unsigned slot);
void stage11_kind_31(unsigned slot);
void stage11_kind_34(unsigned slot);

#endif
