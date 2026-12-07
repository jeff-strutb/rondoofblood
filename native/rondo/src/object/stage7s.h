/*
 * stage7s.h: zStage 7's secret route's object kinds (the overlay at sector 0CA9, its table at $AB9D), one function for
 * each handler the table names that the stage owns. stage7s.c is the dispatch; a kind is added here and as a case there.
 */
#ifndef RONDO_OBJECT_STAGE7S_H
#define RONDO_OBJECT_STAGE7S_H

#include <stdio.h>
#include <stdlib.h>

#include "object/object.h"

/* A state or substate past its jump table's last entry: the original reads the bytes after the table as an address, so the run stops
   with the routine, the value and the table's entry count. */
static inline void stage7s_past_the_table(const char *routine, unsigned value, unsigned count)
{
    fprintf(stderr, "rondo: stage7s: %s: %u is past the table's %u entries\n", routine, value, count);
    exit(1);
}

/* The own state of the eyes (kind $26) and the guard (kind $28): the number the boss gave them when it started them. */
typedef OBJECT_OWN_VIEW {
    uint8_t number;
} Stage7sNumbered;
OBJECT_OWN_FITS(Stage7sNumbered);

/* The own state of an orbiter (kind $2C): the number the boss gave it when it started it, the angle on its circle and its count. */
typedef OBJECT_OWN_VIEW {
    uint8_t number;
    uint8_t angle;
    uint8_t wait;
} Stage7sOrbiter;
OBJECT_OWN_FITS(Stage7sOrbiter);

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
