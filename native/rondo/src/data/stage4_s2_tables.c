/*
 * stage4_s2_tables.c: the tables of stage 4's second slice of objects (stage4_s2_tables.h), at the addresses the original's code
 * read them at, in the objects' overlay.
 */
#include "data/object_tables.h"
#include "data/stage4_s2_tables.h"

#define LOB_SPEEDS 0xBA21u
#define LOB_LIST 0xB848u
#define FALL_LISTS 0xBA89u

static uint8_t byte_at(unsigned address)
{
    return *overlay_bytes((uint16_t)address);
}

static uint16_t word_at(unsigned address)
{
    return (uint16_t)(byte_at(address) | byte_at(address + 1u) << 8);
}

uint16_t stage4_lob_speed(uint8_t row)
{
    return word_at(LOB_SPEEDS + row);
}

const uint8_t *stage4_lob_list(void)
{
    return overlay_bytes(LOB_LIST);
}

const uint8_t *stage4_fall_list(uint8_t row)
{
    return overlay_bytes(word_at(FALL_LISTS + row));
}
