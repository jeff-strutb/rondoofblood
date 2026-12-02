/*
 * stage5_more_tables.c: see stage5_more_tables.h. The tables lie $18 bytes into the places the record names ($A146 and $A166).
 */
#include "data/object_tables.h"
#include "data/stage5_more_tables.h"

#define MARK_TABLE_FIRST 0xA146u
#define MARK_TABLE_MODE_TWO 0xA166u
#define SPARK_SPEEDS 0xCE70u
#define SPARK_SPEED_STRIDE 2u           /* a speed every second byte */
#define MARK_TABLE_OFFSET 0x18u         /* the beat is looked up this far into each table */

uint8_t stage5_more_mark_beat(unsigned mode_two, unsigned beat)
{
    unsigned table = mode_two ? MARK_TABLE_MODE_TWO : MARK_TABLE_FIRST;

    return *overlay_bytes((uint16_t)(table + MARK_TABLE_OFFSET + (beat & (STAGE5_MARK_BEATS - 1u))));
}

uint8_t stage5_more_spark_speed(unsigned row)
{
    return *overlay_bytes((uint16_t)(SPARK_SPEEDS + SPARK_SPEED_STRIDE * (row & (STAGE5_SPARK_ROWS - 1u))));
}
