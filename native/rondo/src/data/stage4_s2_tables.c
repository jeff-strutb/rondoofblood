/*
 * stage4_s2_tables.c: the tables of stage 4's second slice of objects (stage4_s2_tables.h), at the addresses the original's code
 * read them at, in the objects' overlay.
 */
#include "data/object_tables.h"
#include "data/stage4_s2_tables.h"

#define LOB_SPEEDS 0xBA21u
#define LOB_LIST 0xB848u
#define FALL_LISTS 0xBA89u
#define SHOT_LEVEL 0xBEC9u
#define SHOT_HOP 0xBECDu
#define SHOT_START 0xBEF9u
#define SHOT_LIST 0xBF2Fu
#define STEER 0xBF78u
#define LEAP 0xC00Cu
#define BOSS_PLACES 0xC0D7u
#define CIRCLE_LIST 0xC11Au
#define SPARK_TIMES 0xC166u
#define SPARK_SPEEDS 0xC176u
#define WATER_LIST 0xC21Au
#define WATER_LEVELS 0xC21Fu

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

uint16_t stage4_shot_level_speed(uint8_t number)
{
    return word_at(SHOT_LEVEL + 2u * number);
}

uint16_t stage4_shot_hop_speed(uint8_t row)
{
    return word_at(SHOT_HOP + row);
}

uint8_t stage4_shot_start(uint8_t row, unsigned k)
{
    return byte_at(SHOT_START + row + k);
}

const uint8_t *stage4_shot_list(void)
{
    return overlay_bytes(SHOT_LIST);
}

uint8_t stage4_steer(uint8_t row, unsigned k)
{
    return byte_at(STEER + row + k);
}

uint8_t stage4_leap_speed(uint8_t facing)
{
    return byte_at(LEAP + facing);
}

uint16_t stage4_boss_place(uint8_t row)
{
    return word_at(BOSS_PLACES + row);
}

const uint8_t *stage4_circle_list(void)
{
    return overlay_bytes(CIRCLE_LIST);
}

uint8_t stage4_spark_time(uint8_t index)
{
    return byte_at(SPARK_TIMES + index);
}

uint8_t stage4_spark_speed(uint8_t index)
{
    return byte_at(SPARK_SPEEDS + index);
}

const uint8_t *stage4_water_list(void)
{
    return overlay_bytes(WATER_LIST);
}

uint16_t stage4_water_level(uint8_t row)
{
    return word_at(WATER_LEVELS + row);
}
