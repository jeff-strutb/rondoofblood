/*
 * stage2_b_tables.c: see stage2_b_tables.h.
 */
#include "data/object_tables.h"
#include "data/stage2_b_tables.h"

static const uint16_t places[S2B_TABLE_COUNT] = {
    [S2B_RUBBLE_LISTS] = 0xC38Cu,
    [S2B_LIST_PUFF] = 0xC3F4u,
    [S2B_LISTS_BY_ARG] = 0xC4A1u,
    [S2B_WATER_SCRIPTS] = 0xC4B6u,
    [S2B_LIST_RAFT] = 0xC64Bu,
    [S2B_RAFT_BOB] = 0xC7E6u,
};

#define PART_SCRIPTS 0x9C1Au            /* the stage overlay's table, in the stage overlay's bank */

const uint8_t *stage2_b_bytes(Stage2BTable table)
{
    return overlay_bytes(places[table]);
}

const uint8_t *stage2_b_list_by_word(Stage2BTable table, unsigned index)
{
    const uint8_t *word = overlay_bytes((uint16_t)(places[table] + 2u * index));

    return overlay_bytes((uint16_t)(word[0] | word[1] << 8));
}

uint8_t stage2_part_script(unsigned row)
{
    return stage_overlay_byte((uint16_t)(PART_SCRIPTS + row));
}
