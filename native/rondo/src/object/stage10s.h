/*
 * stage10s.h: zStage 10's secret route's object kinds (the overlay at sector 10C9, its table at $AB4A), one function for
 * each handler the table names that the stage owns. stage10s.c is the dispatch; a kind is added here and as a case there.
 */
#ifndef RONDO_OBJECT_STAGE10S_H
#define RONDO_OBJECT_STAGE10S_H

#include "object/object.h"

/* The riser's own state (kind $24); its spawner (kind $23) sets its pick. */
typedef OBJECT_OWN_VIEW {
    uint16_t sway;                      /* places 0 (angle) and 1 (fraction): its sway's angle, 8.8 */
    uint8_t list;                       /* place 2: its list's number */
    uint8_t pick;                       /* place 3: what its spawner gave it (its low 3 bits pick its list, offset and turn) */
    uint16_t turn;                      /* places 4 (low) and 5 (high): what its sway turns by a frame */
} Stage10sRiser;
OBJECT_OWN_FITS(Stage10sRiser);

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
