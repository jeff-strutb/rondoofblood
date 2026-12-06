/*
 * maria_kind_tables.h: the tables of Maria's objects of kinds 2, 10 (and 12), 17, 23 and 24, as typed readers.
 *
 * They are written at build time as typed arrays (data/maria_kind_data.h, from tools/tablegen/gen_maria_kind.c) and read by
 * maria_kind_tables.c; an index past a table's domain ends the run with a message. Each table's comment names the record's symbol
 * (src/rondo/include/ram.h).
 */
#ifndef RONDO_MARIA_KIND_TABLES_H
#define RONDO_MARIA_KIND_TABLES_H

#include <stdint.h>

/* How far across kind 2 reads, by facing (0 or 1), in signed pixels. */
int8_t maria_kind2_wall_ahead(unsigned facing);         /* MariaKind2WallAhead: for a wall: $0C, -$0C */
int8_t maria_kind2_drop_ahead(unsigned facing);         /* MariaKind2DropAhead: for bit 1 in state 2 */
int8_t maria_kind2_floor_ahead(unsigned facing);        /* MariaKind2FloorAhead: for its floor in state 2 */
int8_t maria_kind2_step_ahead(unsigned facing);         /* MariaKind2StepAhead: for bit 1 on the step */

/* Kind 23's speeds at its start (8.8, signed), by slot less 6 (MariaKind23SpeedsYLo/Hi, XLo/Hi as one value each), and kind 24's by
   slot less 11 (MariaKind24Speeds). */
int16_t maria_kind23_speed_y(unsigned piece);
int16_t maria_kind23_speed_x(unsigned piece);
int16_t maria_kind24_speed_x(unsigned index);
int16_t maria_kind24_speed_y(unsigned index);

#endif
