/*
 * maria_input_data.h: the tables of Maria's overlay that her pad, item, animation and turn routines read, as the game holds them:
 * the schema of gen/maria_input_data.c, which tools/tablegen (gen_maria_input.c) writes from the disc. data/maria_input_tables.c
 * reads them.
 *
 * An array's length is every index the readers' callers (player/maria_input.c, maria_twins.c and the files that start her objects)
 * can give:
 * - the pad sequence by twice the step plus her facing: the step counts on only while the pad's direction (a nonzero multiple of
 *   $10) equals the table's byte, and the third pair is $FF, which no direction equals, so the step is 0 to 3 and the index 0 to 7;
 * - by her state, 0 to 17 (data/maria_data.h);
 * - the invincibility's marks, 0 to 5 (INVINCIBLE_MARKS);
 * - by the item in hand, 0 to 8 (data/maria_data.h);
 * - her X speed on a turn by facing, 0 or 1;
 * - the objects' Y and X speeds by entry: the entries the callers pass, all constants (the generator lists each with its file)
 *   and, for X, the six bytes of item 6's pieces' table: Y 0 to $10, X 0 to $0F.
 */
#ifndef RONDO_MARIA_INPUT_DATA_H
#define RONDO_MARIA_INPUT_DATA_H

#include <stdint.h>


#define MARIA_INPUT_STATES 18
#define MARIA_INPUT_ITEMS 9
#define MARIA_INPUT_MARKS 6
#define MARIA_INPUT_SEQUENCE_BYTES 6    /* MariaPadSequenceDirections: three pairs; the step 3 returns before a read (maria_input.c) */
#define MARIA_INPUT_SPEEDS_Y 17
#define MARIA_INPUT_SPEEDS_X 16

typedef struct MariaInputData {
    uint8_t pad_sequence[MARIA_INPUT_SEQUENCE_BYTES];
    uint8_t turn_states[MARIA_INPUT_STATES];
    uint8_t invincible_scripts[MARIA_INPUT_MARKS];
    uint8_t invincible_marks[MARIA_INPUT_MARKS];
    uint8_t item_costs[MARIA_INPUT_ITEMS];                  /* hearts, a number */
    uint8_t item_crash_lists[MARIA_INPUT_ITEMS];
    uint8_t item_crash_scripts[MARIA_INPUT_ITEMS];
    uint8_t item_use_second_costs[MARIA_INPUT_ITEMS];       /* hearts, a number */
    uint8_t item_use_costs[MARIA_INPUT_ITEMS];              /* hearts, a number */
    uint8_t item_use_lists[MARIA_INPUT_ITEMS];
    uint8_t item_use_scripts[MARIA_INPUT_ITEMS];
    int16_t walk_speeds[2];                                 /* X speeds (8.8, signed) */
    int16_t air_speeds[2];
    int16_t object_speeds_y[MARIA_INPUT_SPEEDS_Y];          /* Y speeds (8.8, signed) */
    int16_t object_speeds_x[MARIA_INPUT_SPEEDS_X];          /* X speeds (8.8, signed) */
} MariaInputData;

extern const MariaInputData maria_input_data;

#endif
