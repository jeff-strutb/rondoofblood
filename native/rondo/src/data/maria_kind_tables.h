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

typedef enum MariaKindTable {
    MKT_KIND2_WALL_AHEAD,               /* MariaKind2WallAhead: how far across kind 2 reads for a wall, by facing: $0C, -$0C (signed) */
    MKT_KIND2_DROP_AHEAD,               /* MariaKind2DropAhead: how far across it reads for bit 1 in state 2, by facing (signed) */
    MKT_KIND2_FLOOR_AHEAD,              /* MariaKind2FloorAhead: how far across it reads for its floor in state 2, by facing (signed) */
    MKT_KIND2_STEP_AHEAD,               /* MariaKind2StepAhead: how far across it reads for bit 1 on the step, by facing (signed) */
    MKT_TABLES
} MariaKindTable;

/* Element `index` of a table. */
uint8_t maria_kind_table8(MariaKindTable table, unsigned index);

/* Kind 23's speeds at its start (8.8, signed), by slot less 6 (MariaKind23SpeedsYLo/Hi, XLo/Hi as one value each), and kind 24's by
   slot less 11 (MariaKind24Speeds). */
int16_t maria_kind23_speed_y(unsigned piece);
int16_t maria_kind23_speed_x(unsigned piece);
int16_t maria_kind24_speed_x(unsigned index);
int16_t maria_kind24_speed_y(unsigned index);

#endif
