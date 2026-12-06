/*
 * stage4_a_tables.c: see stage4_a_tables.h.
 */
#include "data/data_internal.h"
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
    [S4A_SIX_PIECES] = 0xB36Cu,
    [S4A_FACING_LISTS] = 0xB409u,
    [S4A_CHARGE_X] = 0xB3E7u,
    [S4A_CHARGE_Y] = 0xB3E9u,
    [S4A_PICK_SPEEDS] = 0xB513u,
    [S4A_STATE_BY_DISTANCE] = 0xB494u,
    [S4A_PULLS] = 0xB5F9u,
    [S4A_WALK_SPEEDS] = 0xB6ACu,
    [S4A_WALK_TIMERS] = 0xB6B0u,
    [S4A_ALWAYS_LISTS] = 0xB82Cu,
    [S4A_WALK_X] = 0xB804u,
    [S4A_FIRE_TIMERS] = 0xB806u,
    [S4A_HOP_SPEEDS] = 0xB948u,
    [S4A_SIX_BURST] = 0xB9B6u,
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
