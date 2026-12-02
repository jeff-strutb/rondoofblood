/*
 * maria_kind_tables.h: the tables of Maria's objects of kinds 2, 10 (and 12), 17, 23 and 24, as typed readers.
 *
 * They lie in Maria's overlay (data/maria_tables.h: maria_overlay_image) and are read by the place each has in it; where each
 * lies is written once, in maria_kind_tables.c. Each table's comment names the record's symbol (src/rondo/include/ram.h).
 */
#ifndef RONDO_MARIA_KIND_TABLES_H
#define RONDO_MARIA_KIND_TABLES_H

#include <stdint.h>

typedef enum MariaKindTable {
    MKT_KIND2_WALL_AHEAD,               /* MariaKind2WallAhead: how far across kind 2 reads for a wall, by facing: $0C, -$0C (signed) */
    MKT_KIND2_DROP_AHEAD,               /* MariaKind2DropAhead: how far across it reads for bit 1 in state 2, by facing (signed) */
    MKT_KIND2_FLOOR_AHEAD,              /* MariaKind2FloorAhead: how far across it reads for its floor in state 2, by facing (signed) */
    MKT_KIND2_STEP_AHEAD,               /* MariaKind2StepAhead: how far across it reads for bit 1 on the step, by facing (signed) */
    MKT_KIND23_SPEEDS_Y_LO,             /* MariaKind23SpeedsYLo: kind 23's Y speed low byte at its start, by slot less 6 (9) */
    MKT_KIND23_SPEEDS_Y_HI,             /* MariaKind23SpeedsYHi: the high byte (9) */
    MKT_KIND23_SPEEDS_X_LO,             /* MariaKind23SpeedsXLo: its X speed low byte (9) */
    MKT_KIND23_SPEEDS_X_HI,             /* MariaKind23SpeedsXHi: the high byte (9) */
    MKT_KIND24_SPEEDS,                  /* MariaKind24Speeds: kind 24's X and Y speed words (X low, X high, Y low, Y high), four bytes by slot less 11 */
    MKT_TABLES
} MariaKindTable;

/* Element `index` of a table. */
uint8_t maria_kind_table8(MariaKindTable table, unsigned index);

#endif
