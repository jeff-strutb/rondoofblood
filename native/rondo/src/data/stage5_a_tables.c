/*
 * stage5_a_tables.c: the tables of zStage 5's first piece of objects (stage5_a_tables.h), at the addresses the original's code read
 * them at, in the objects' overlay.
 */
#include "data/data_internal.h"
#include "data/object_tables.h"
#include "data/stage5_a_tables.h"

#define TILE_RECORDS 0xB3A7u            /* 16 bytes each: the first is the breaks the piece takes */
#define TILE_ENTRIES 0xB3B7u
#define WALL_FRAMES 0xAF3Eu
#define BANNER_TEXTS 0xAFC3u
#define GLYPH_PLACES 0xB0AFu
#define COLUMN_PLACES 0xB19Fu
#define STONE_X 0xB208u
#define STONE_Y 0xB20Eu
#define STONE_SPEEDS 0xB214u
#define WAVE_DESTINATIONS 0xB2BDu
#define WAVE_SOURCES 0xB2D5u
#define CARRY_TIMES 0xB470u
#define SPARK_SPEEDS 0xCE70u
#define EXPIRE_LISTS 0xBDF8u
#define FACE_FRAMES 0xC787u

static uint8_t byte_at(unsigned address)
{
    return *overlay_bytes((uint16_t)address);
}

static uint16_t word_at(unsigned address)
{
    return (uint16_t)(byte_at(address) | byte_at(address + 1u) << 8);
}

uint8_t stage5_tile_record(uint8_t y, unsigned field)
{
    return byte_at(TILE_RECORDS + y + field);
}

uint8_t stage5_tile_entry(uint8_t index)
{
    return byte_at(TILE_ENTRIES + index);
}

uint8_t stage5_wall_broken_frame(uint8_t arg)
{
    return byte_at(WALL_FRAMES + arg);
}

uint16_t stage5_banner_text(uint8_t row)
{
    return word_at(BANNER_TEXTS + row);
}

uint16_t stage5_text_code(uint16_t place)
{
    return (uint16_t)(byte_at(place) << 8 | byte_at(place + 1u));
}

uint16_t stage5_text_next(uint16_t place)
{
    return (uint16_t)(place + 2u);
}

TileWord stage5_glyph_place(uint8_t row)
{
    return tile_word_of(word_at(GLYPH_PLACES + row));
}

MapPlace stage5_column_place(uint8_t row)
{
    return map_place_of(word_at(COLUMN_PLACES + row), SCREEN_MAP_COLUMNS);
}

uint8_t stage5_stone_x_offset(uint8_t stone)
{
    return byte_at(STONE_X + stone);
}

uint8_t stage5_stone_y_offset(uint8_t stone)
{
    return byte_at(STONE_Y + stone);
}

uint8_t stage5_stone_speed(uint8_t stone)
{
    return byte_at(STONE_SPEEDS + stone);
}

TileWord stage5_wave_destination(uint8_t index)
{
    return tile_word_of(word_at(WAVE_DESTINATIONS + index));
}

TileWord stage5_wave_source(uint8_t phase, uint8_t run)
{
    return tile_word_of(word_at(word_at(WAVE_SOURCES + 2u * (phase & 0x07u)) + 2u * run));
}

uint8_t stage5_carry_time(uint8_t row)
{
    return byte_at(CARRY_TIMES + row);
}

uint8_t stage5_spark_speed(uint8_t row)
{
    return byte_at(SPARK_SPEEDS + row);
}

const uint8_t *stage5_expire_list(uint8_t row)
{
    return overlay_bytes((uint16_t)word_at(EXPIRE_LISTS + row));
}

uint8_t stage5_face_frame(uint8_t index)
{
    return byte_at(FACE_FRAMES + index);
}
