/*
 * stage2_a_tables.c: see stage2_a_tables.h. The places are the objects' overlay of stage 2 (sector 051B to 051C, $B000 to $BDFF).
 */
#include "data/object_tables.h"
#include "data/stage2_a_tables.h"

static const uint16_t places[S2A_TABLE_COUNT] = {
    [S2A_LIST_THROWN_PIECE] = 0xB018u,
    [S2A_LIST_BREAK_AT_FIVE] = 0xB075u,
    [S2A_RELEASE_SPEEDS] = 0xB125u,
    [S2A_FALL_LISTS] = 0xB14Du,
    [S2A_BOUNCE_SPEEDS] = 0xB1C3u,
    [S2A_LIST_FALL_OR_LEAVE] = 0xB21Eu,
    [S2A_SPAWN_TIMERS] = 0xB2DFu,
    [S2A_LIST_WALK_START] = 0xB37Fu,
    [S2A_LIST_JUMP_LAND] = 0xB3B8u,
    [S2A_SIDE_SPEEDS] = 0xB3BFu,
    [S2A_LIST_WALK_STEP] = 0xB45Eu,
    [S2A_TURN_LISTS] = 0xB498u,
    [S2A_LIST_THROW] = 0xB57Au,
    [S2A_THROW_KINDS] = 0xB59Du,
    [S2A_THROW_SPEEDS] = 0xB5A5u,
    [S2A_LIST_WALK_NEAR] = 0xB62Fu,
    [S2A_WALK_NEAR_SPEEDS] = 0xB644u,
    [S2A_LIST_TO_STATE_2] = 0xB66Bu,
    [S2A_LIST_FOLLOW] = 0xB819u,
    [S2A_LAND_SPEEDS] = 0xB83Au,
    [S2A_LIST_COUNT_OUT] = 0xB86Cu,
};

const uint8_t *stage2_a_bytes(Stage2ATable table)
{
    return overlay_bytes(places[table]);
}

const uint8_t *stage2_a_list_by_word(Stage2ATable table, unsigned index)
{
    const uint8_t *word = overlay_bytes((uint16_t)(places[table] + 2u * index));

    return overlay_bytes((uint16_t)(word[0] | word[1] << 8));
}
