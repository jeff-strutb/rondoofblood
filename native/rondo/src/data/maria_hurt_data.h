/*
 * maria_hurt_data.h: the tables of Maria's hit (state 9) as the game holds them: the schema of gen/maria_hurt_data.c, which
 * tools/tablegen (gen_maria_hurt.c) writes from the disc. data/maria_hurt_tables.c reads them.
 *
 * An array's length is every index the readers give: the reaction by state is eighteen words (the reader takes its state modulo
 * 18, as the original's table has eighteen words), the hurt steps twelve (modulo 12), the speeds two (the side's low bit); the
 * throw kind by the state she was hit in (STATE_BEFORE_HIT, her state 0 to 17: see data/maria_data.h) is read at that index
 * unreduced, so 18 bytes (state 17 reads the byte after the original's table, as the old reader does).
 */
#ifndef RONDO_MARIA_HURT_DATA_H
#define RONDO_MARIA_HURT_DATA_H

#include <stdint.h>

#include "data/maria_hurt_tables.h"

#define MARIA_HURT_STATES 18
#define MARIA_HURT_STEPS 12

typedef struct MariaHurtData {
    MariaHurtReaction reactions[MARIA_HURT_STATES];
    MariaHurtStepKind step_kinds[MARIA_HURT_STEPS];
    /* [0..16]: MariaHurtThrowKinds $B4B3 to MariaThrowSpeedsX $B4C4, 17 bytes; [17]: the byte after the table, read for state 17
       (reference maria_hurt.c hurt_kind_three: STATE_BEFORE_HIT 17 indexes MariaHurtThrowKinds+17) */
    uint8_t throw_kinds[MARIA_HURT_STATES];
    uint16_t knock_speeds[2];
    uint16_t throw_speeds_x[2];
    uint16_t thrown_land_speeds_x[2];
} MariaHurtData;

extern const MariaHurtData maria_hurt_data;

#endif
