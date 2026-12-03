/*
 * stage11_tables.c: see stage11_tables.h. The places are addresses in the objects' overlay at sector 1179.
 */
#include "data/data_internal.h"
#include "data/stage11_tables.h"

static const uint16_t places[S11_TABLE_COUNT] = {
    [S11_BAT_LISTS] = 0xB60Au,
    [S11_BAT_CHARGE_X] = 0xB5F3u,
    [S11_BAT_STATE_BY_DISTANCE] = 0xB663u,
    [S11_BAT_PICK_SPEEDS] = 0xB6E2u,
    [S11_BAT_PULLS] = 0xB7C8u,
    [S11_BAT_WALK_SPEEDS] = 0xB87Bu,
    [S11_BAT_WALK_TIMERS] = 0xB87Fu,
    [S11_BAT_SIX_PIECES] = 0xB596u,
    [S11_FOLLOW_BOXES] = 0xC2EEu,
    [S11_FALL_FRAMES] = 0xC35Au,
    [S11_SPIN_SPEEDS] = 0xD77Eu,
    [S11_SPIN_LIST] = 0xD7B2u,
    [S11_SPIN_BOXES] = 0xD966u,
    [S11_ARM_BOXES] = 0xD8DAu,
    [S11_COPY_ROWS] = 0xB3ECu,
    [S11_LAUNCH_SPEEDS] = 0xB992u,
    [S11_LAUNCH_LIST] = 0xB996u,
    [S11_PASS_LIST] = 0xC3C2u,
    [S11_SHIELD_BOXES] = 0xCE70u,
};

const uint8_t *stage11_bytes(Stage11Table table)
{
    return overlay_bytes(places[table]);
}

const uint8_t *stage11_list_by_word(Stage11Table table, unsigned index)
{
    const uint8_t *word = overlay_bytes((uint16_t)(places[table] + 2u * index));

    return overlay_bytes((uint16_t)(word[0] | word[1] << 8));
}
