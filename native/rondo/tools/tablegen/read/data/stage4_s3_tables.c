/*
 * stage4_s3_tables.c: stage 4's third slice's tables (see stage4_s3_tables.h). Each place is the address the original's code reads
 * it at, in the objects' overlay at $A000 (banks 8 and 9).
 */
#include "data/data_internal.h"
#include "data/object_tables.h"
#include "data/stage4_s3_tables.h"

static const uint16_t list_places[] = {
    [S4S3_LIST_GHOST_DRIFT] = 0xCC89u,
    [S4S3_LIST_PICTURE_BY_RISE] = 0xCCD6u,
    [S4S3_LIST_GHOUL_WALK] = 0xCD4Cu,
    [S4S3_LIST_THROW] = 0xCE40u,
    [S4S3_LIST_SINK_PALE] = 0xCF27u,
    [S4S3_LIST_BONE] = 0xCF91u,
};

static const uint16_t table_places[] = {
    [S4S3_SEGMENT_FRAMES] = 0xC970u,
    [S4S3_SEGMENT_PULLS] = 0xC9F6u,
    [S4S3_EMIT_KINDS] = 0xCAA9u,
    [S4S3_GHOST_LIVES] = 0xCB72u,
    [S4S3_GHOST_PLACE_X] = 0xCB9Cu,
    [S4S3_GHOST_PLACE_Y] = 0xCBA4u,
    [S4S3_SCROLL_SHIFTS] = 0xCBC7u,
    [S4S3_GHOST_LEAPS] = 0xCC79u,
    [S4S3_WALK_SPEEDS] = 0xCD9Bu,
    [S4S3_ATTACK_CHOICES] = 0xCE04u,
    [S4S3_LEAP_WALK_SPEEDS] = 0xCE14u,
    [S4S3_BOUNCES] = 0xCE7Cu,
    [S4S3_LEAP_SLOWS] = 0xCEE2u,
    [S4S3_BONE_SPEEDS] = 0xCF8Du,
    [S4S3_EDGE_SIDES] = 0xD01Du,
    [S4S3_EDGE_ROWS] = 0xD025u,
};

const uint8_t *stage4_s3_list(Stage4S3List list)
{
    return overlay_bytes(list_places[list]);
}

uint8_t stage4_s3_byte(Stage4S3Table table, unsigned index)
{
    return overlay_bytes((uint16_t)(table_places[table] + index))[0];
}

uint16_t stage4_s3_word(Stage4S3Table table, unsigned index)
{
    return (uint16_t)(stage4_s3_byte(table, 2u * index) | stage4_s3_byte(table, 2u * index + 1u) << 8);
}
