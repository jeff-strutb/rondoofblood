/*
 * stage2_b_tables.h: the tables of stage 2's kinds of the second slice (the record's stage02_objects_c.c to _d.c, 051D:302 to 051E:009:
 * the objects' overlay at $C300 to $C829, and the stage overlay's table of the scripts a part starts). A place never leaves this area.
 */
#ifndef RONDO_DATA_STAGE2_B_TABLES_H
#define RONDO_DATA_STAGE2_B_TABLES_H

#include <stdint.h>

typedef enum Stage2BTable {
    S2B_RUBBLE_LISTS,           /* the lists kind $4F steps, a word by its start argument */
    S2B_LIST_PUFF,              /* kind $50's list */
    S2B_LISTS_BY_ARG,           /* the lists kind $3F steps, a word by its start argument */
    S2B_WATER_SCRIPTS,          /* kind $34's sixteen script numbers */
    S2B_LIST_RAFT,              /* the raft's list */
    S2B_RAFT_BOB,               /* its Y by bob step */
    S2B_TABLE_COUNT
} Stage2BTable;

const uint8_t *stage2_b_bytes(Stage2BTable table);
const uint8_t *stage2_b_list_by_word(Stage2BTable table, unsigned index);

/* The script kind $2A starts, from the stage overlay's table: a script for each part of the stage and character (`row` is twice the
   part plus the character, the part counted from 1). */
uint8_t stage2_part_script(unsigned row);

#endif
