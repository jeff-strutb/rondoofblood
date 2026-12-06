/*
 * maria_kind_data.h: the tables of Maria's objects of kinds 2, 10 (and 12), 17, 23 and 24 as the game holds them: the schema of
 * gen/maria_kind_data.c, which tools/tablegen (gen_maria_kind.c) writes from the disc. data/maria_kind_tables.c reads them.
 *
 * An array's length is every index the readers' callers (player/maria_kind2.c, maria_kind23.c) can give:
 * - by facing: an object's facing_left, 0 or 1 (every writer in player/maria_*.c stores 0, 1, a xor with 1 or her facing; see
 *   data/maria_data.h);
 * - kind 23, by slot less 6: the kind is started only in slots 6 to 14 (maria_kind23.c K23_FIRST, K23_PIECES: kind 17 makes
 *   those nine), so 0 to 8;
 * - kind 24, an X speed and a Y speed by slot less 11: the kind is made only in slots 11 to 14 (maria_e2_objects.c CLAIM_FIRST to
 *   CLAIM_END, CLAIMED_KIND $18), so 0 to 3.
 */
#ifndef RONDO_MARIA_KIND_DATA_H
#define RONDO_MARIA_KIND_DATA_H

#include <stdint.h>

#include "data/maria_kind_tables.h"

#define MARIA_KIND_FACINGS 2
#define MARIA_KIND23_PIECES 9
#define MARIA_KIND24_SLOTS 4

typedef struct MariaKindData {
    uint8_t kind2_wall_ahead[MARIA_KIND_FACINGS];
    uint8_t kind2_drop_ahead[MARIA_KIND_FACINGS];
    uint8_t kind2_floor_ahead[MARIA_KIND_FACINGS];
    uint8_t kind2_step_ahead[MARIA_KIND_FACINGS];
    int16_t kind23_speeds_y[MARIA_KIND23_PIECES];           /* speeds (8.8), by slot less 6 */
    int16_t kind23_speeds_x[MARIA_KIND23_PIECES];
    int16_t kind24_speeds_x[MARIA_KIND24_SLOTS];            /* by slot less 11 */
    int16_t kind24_speeds_y[MARIA_KIND24_SLOTS];
} MariaKindData;

extern const MariaKindData maria_kind_data;

#endif
