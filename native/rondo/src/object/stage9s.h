/*
 * stage9s.h: zStage 9's secret route's object kinds (the overlay at sector 0F69, its table at $AA35), one function for
 * each handler the table names that the stage owns. stage9s.c is the dispatch; a kind is added here and as a case there.
 */
#ifndef RONDO_OBJECT_STAGE9S_H
#define RONDO_OBJECT_STAGE9S_H

#include <stdio.h>
#include <stdlib.h>

#include "object/object.h"

/* A state or substate past its jump table's last entry: the original reads the bytes after the table as an address, so the run stops
   with the routine, the value and the table's entry count. */
static inline void stage9s_past_the_table(const char *routine, unsigned value, unsigned count)
{
    fprintf(stderr, "rondo: stage9s: %s: %u is past the table's %u entries\n", routine, value, count);
    exit(1);
}

/* The boss's own state (kind $28, in slot $50); the flyer (kind $27) sets may_leap as it dies. */
#define STAGE9S_BOSS_SLOT 0x50u
typedef OBJECT_OWN_VIEW {
    uint8_t list;                       /* its frame list (0 to 15) */
    uint8_t escape;                     /* the presses left before the player shakes free */
    uint8_t may_leap;                   /* nonzero once the flyer is dead: a damaging hit sends it leaping away */
    uint8_t dissolve_count;             /* its dissolve's frames left */
    uint8_t dissolve_progress;          /* its dissolve's progress through the stage's bit rows */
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
