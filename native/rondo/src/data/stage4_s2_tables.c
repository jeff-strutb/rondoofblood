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
#define TAIL_BOBS 0xC360u
#define TAIL_SPEEDS 0xC362u
#define TAIL_LIST 0xC366u
#define BURNING_LIST 0xC3B4u
#define BURNING_LEVELS 0xC3C1u
#define BURNING_TIMES 0xC3F5u
#define EMBER_SPEEDS 0xC3FDu
#define SPAWN_WAITS 0xC445u
#define ENTER_PLACES 0xC4C6u
#define WALK_SPEEDS 0xC4EAu
#define WALK_LISTS 0xC544u
#define SPARK_LIST 0xC573u
#define EMIT_WAITS 0xC5E7u
#define STEP_LIST 0xC610u
#define CHAIN_POWERS 0xC740u
#define RIDER_PLACES 0xC7A9u
#define BOUNCE_SPEEDS 0xC7E3u
#define THROWER_FACES 0xBAF4u
#define THROWER_WALK_SPEEDS 0xBBD4u
#define THROWER_WALK_LIST 0xBBD8u
#define THROWER_WAITS 0xBC16u
#define THROWER_MOVES 0xBCA5u
#define THROWER_LIST_A 0xBCF7u
#define THROWER_LIST_B 0xBD3Bu
#define THROWER_LIST_C 0xBD59u
#define THROWER_DASH_LIST 0xBD98u
#define THROWER_DASH_SPEEDS 0xBDB1u
#define THROWER_BOUNCES 0xBDF5u
#define THROWER_BURNING_LIST 0xBE03u
#define THROWER_SPARK_TIMES 0xBE46u
#define THROWER_SPARK_SPEEDS 0xBE4Eu
#define THROWER_THROWS 0xBFCCu
#define RAISE_LIST 0xC8BCu
#define HOMING_LIST 0xC922u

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

uint8_t stage4_tail_bob(uint8_t phase)
{
    return byte_at(TAIL_BOBS + phase);
}

uint16_t stage4_tail_speed(uint8_t row)
{
    return word_at(TAIL_SPEEDS + row);
}

const uint8_t *stage4_tail_list(void)
{
    return overlay_bytes(TAIL_LIST);
}

const uint8_t *stage4_burning_list(void)
{
    return overlay_bytes(BURNING_LIST);
}

uint16_t stage4_burning_level(uint8_t row)
{
    return word_at(BURNING_LEVELS + row);
}

uint8_t stage4_burning_time(uint8_t index)
{
    return byte_at(BURNING_TIMES + index);
}

uint8_t stage4_ember_speed(uint8_t row, unsigned k)
{
    return byte_at(EMBER_SPEEDS + row + k);
}

uint8_t stage4_spawn_wait(uint8_t row)
{
    return byte_at(SPAWN_WAITS + row);
}

uint16_t stage4_enter_place(uint8_t row)
{
    return word_at(ENTER_PLACES + row);
}

uint16_t stage4_walk_speed(uint8_t row)
{
    return word_at(WALK_SPEEDS + row);
}

const uint8_t *stage4_walk_list(uint8_t row)
{
    return overlay_bytes(word_at(WALK_LISTS + row));
}

const uint8_t *stage4_spark_list(void)
{
    return overlay_bytes(SPARK_LIST);
}

uint8_t stage4_emit_wait(uint8_t row, unsigned k)
{
    return byte_at(EMIT_WAITS + row + k);
}

const uint8_t *stage4_step_list(void)
{
    return overlay_bytes(STEP_LIST);
}

uint8_t stage4_chain_power(uint8_t link)
{
    return byte_at(CHAIN_POWERS + link);
}

uint8_t stage4_rider_place(uint8_t argument)
{
    return byte_at(RIDER_PLACES + argument);
}

uint16_t stage4_bounce_speed(uint8_t row)
{
    return word_at(BOUNCE_SPEEDS + row);
}

const uint8_t *stage4_raise_list(void)
{
    return overlay_bytes(RAISE_LIST);
}

const uint8_t *stage4_homing_list(void)
{
    return overlay_bytes(HOMING_LIST);
}

uint8_t stage4_thrower_faces(uint8_t state)
{
    return byte_at(THROWER_FACES + state);
}

uint16_t stage4_thrower_walk_speed(uint8_t row)
{
    return word_at(THROWER_WALK_SPEEDS + row);
}

const uint8_t *stage4_thrower_walk_list(void)
{
    return overlay_bytes(THROWER_WALK_LIST);
}

uint8_t stage4_thrower_wait(uint8_t row)
{
    return byte_at(THROWER_WAITS + row);
}

uint8_t stage4_thrower_move(uint8_t row)
{
    return byte_at(THROWER_MOVES + row);
}

const uint8_t *stage4_thrower_list(unsigned which)
{
    static const unsigned lists[3] = { THROWER_LIST_A, THROWER_LIST_B, THROWER_LIST_C };

    return overlay_bytes((uint16_t)lists[which]);
}

const uint8_t *stage4_thrower_dash_list(void)
{
    return overlay_bytes(THROWER_DASH_LIST);
}

uint16_t stage4_thrower_dash_speed(uint8_t row)
{
    return word_at(THROWER_DASH_SPEEDS + row);
}

uint16_t stage4_thrower_bounce(uint8_t row)
{
    return word_at(THROWER_BOUNCES + row);
}

const uint8_t *stage4_thrower_burning_list(void)
{
    return overlay_bytes(THROWER_BURNING_LIST);
}

uint8_t stage4_thrower_spark_time(uint8_t index)
{
    return byte_at(THROWER_SPARK_TIMES + index);
}

uint8_t stage4_thrower_spark_speed(uint8_t row, unsigned k)
{
    return byte_at(THROWER_SPARK_SPEEDS + row + k);
}

uint8_t stage4_thrower_throw_speed(uint8_t row, unsigned k)
{
    return byte_at(THROWER_THROWS + row + k);
}
