/*
 * stage4_a_tables.c: see stage4_a_tables.h.
 */
#include "data/object_tables.h"
#include "data/stage4_a_tables.h"

static const uint16_t places[S4A_TABLE_COUNT] = {
    [S4A_SHATTER_LEVELS] = 0xAC60u,
    [S4A_DROP_LEVELS] = 0xAC9Fu,
    [S4A_SHARDS] = 0xACFEu,
    [S4A_FALL_LISTS] = 0xADE7u,
    [S4A_LANTERN_PLACES] = 0xAF05u,
    [S4A_LANTERN_SPEEDS] = 0xAF0Du,
    [S4A_SHARD_FRAMES] = 0xAFD7u,
    [S4A_SHARD_SPEEDS] = 0xAFDBu,
    [S4A_ARG_LISTS] = 0xAFEBu,
    [S4A_ORBIT_KICKS] = 0xB17Eu,
    [S4A_LINK_DROPS] = 0xB199u,
    [S4A_LINK_DELAYS] = 0xB1C8u,
    [S4A_LIST_BOB] = 0xB234u,
    [S4A_LIST_WAIT_PLAYER] = 0xB297u,
    [S4A_LIST_FADE_CD] = 0xB2CCu,
};

const uint8_t *stage4_a_bytes(Stage4ATable table)
{
    return overlay_bytes(places[table]);
}

const uint8_t *stage4_a_list_by_word(Stage4ATable table, unsigned index)
{
    const uint8_t *word = overlay_bytes((uint16_t)(places[table] + 2u * index));

    return overlay_bytes((uint16_t)(word[0] | word[1] << 8));
}
