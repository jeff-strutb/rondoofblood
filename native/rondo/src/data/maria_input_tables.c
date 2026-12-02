/*
 * maria_input_tables.c: Maria's pad, item, animation and turn tables, read from her overlay by their places in it. This is the
 * one file that knows where each lies (maria_input_tables.h). Every address is the record's: Richter's table address plus the
 * distance her copy lies from it, or her own table's address.
 */
#include "data/maria_input_tables.h"

enum { OVERLAY_BYTES = 16 * 1024, ANIMATION_LISTS = 0xBF3D };

static const uint16_t byte_at[MIT_BYTE_TABLES] = {
    [MIT_PAD_SEQUENCE] = 0xB96B, [MIT_TURN_STATES] = 0xBA54, [MIT_INVINCIBLE_SCRIPTS] = 0xBABB,
    [MIT_INVINCIBLE_MARKS] = 0xBAC1, [MIT_ITEM_COSTS] = 0xBD4A, [MIT_ITEM_CRASH_LISTS] = 0xBD53,
    [MIT_ITEM_CRASH_SCRIPTS] = 0xBD5C, [MIT_ITEM_USE_SECOND_COSTS] = 0xBCD5, [MIT_ITEM_USE_COSTS] = 0xBCDE,
    [MIT_ITEM_USE_LISTS] = 0xBCE7, [MIT_ITEM_USE_SCRIPTS] = 0xBCF0
};

static const uint16_t word_at[MIT_WORD_TABLES - MIT_WALK_SPEEDS] = {
    [MIT_WALK_SPEEDS - MIT_WALK_SPEEDS] = 0xA9C5, [MIT_AIR_SPEEDS - MIT_WALK_SPEEDS] = 0xA9C1,
    [MIT_OBJECT_SPEEDS_Y - MIT_WALK_SPEEDS] = 0xC29A, [MIT_OBJECT_SPEEDS_X - MIT_WALK_SPEEDS] = 0xC2ED
};

/* The byte at a run address; 0 for an address outside the overlay. */
static uint8_t at(unsigned address)
{
    unsigned base;
    const uint8_t *image = maria_overlay_image(&base);

    if (address < base || address - base >= OVERLAY_BYTES)
        return 0;
    return image[address - base];
}

uint8_t maria_input_table8(MariaInputTable table, unsigned index)
{
    return at(byte_at[table] + index);
}

uint16_t maria_input_table16(MariaInputTable table, unsigned index)
{
    unsigned address = word_at[table - MIT_WALK_SPEEDS] + 2 * index;

    return (uint16_t)(at(address) | at(address + 1) << 8);
}

const uint8_t *maria_animation_list(unsigned animation)
{
    unsigned base;
    const uint8_t *image = maria_overlay_image(&base);
    unsigned entry = ANIMATION_LISTS + 2 * animation;
    unsigned list = at(entry) | at(entry + 1) << 8;

    return &image[list - base];
}
