/*
 * stage5_more_tables.h: the one table of the routines zStage 5's piece B takes from other record files (enemies_stage09_temp.c's
 * TouchesPlayerMark), read from the objects' overlay at the address the original's code read it at.
 */
#ifndef RONDO_STAGE5_MORE_TABLES_H
#define RONDO_STAGE5_MORE_TABLES_H

#include <stdint.h>

#define STAGE5_MARK_BEATS 8u            /* the beats of the wave counter (its three low bits) a mark table has an answer for */

/* The answer for the beat (0 to STAGE5_MARK_BEATS less one): in the time-slowing mode 2 the second table's, else the first's. */
uint8_t stage5_more_mark_beat(unsigned mode_two, unsigned beat);

#endif
