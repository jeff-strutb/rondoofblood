/*
 * stage9s.h: zStage 9's secret route's object kinds (the overlay at sector 0F69, its table at $AA35), one function for
 * each handler the table names that the stage owns. stage9s.c is the dispatch; a kind is added here and as a case there.
 */
#ifndef RONDO_OBJECT_STAGE9S_H
#define RONDO_OBJECT_STAGE9S_H

#include "object/object.h"

/* The boss's own state (kind $28, in slot $50); the flyer (kind $27) sets its place 3 as it dies. */
#define STAGE9S_BOSS_SLOT 0x50u
typedef OBJECT_OWN_VIEW {
    uint8_t list;                       /* place 0: its frame list (0 to 15) */
    uint8_t unused_1;
    uint8_t escape;                     /* place 2: the presses left before the player shakes free */
    uint8_t may_leap;                   /* place 3: nonzero once the flyer is dead: a damaging hit sends it leaping away */
    uint8_t unused_4_to_10[7];
    uint8_t dissolve_count;             /* place 11: its dissolve's frames left */
    uint8_t dissolve_progress;          /* place 12: its dissolve's progress through the stage's bit rows */
} Stage9sBoss;
OBJECT_OWN_FITS(Stage9sBoss);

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
