/*
 * maria_kind_tables.c: the tables of Maria's objects of kinds 2, 10, 12, 17, 23 and 24, read from her overlay by their places in
 * it (maria_kind_tables.h). The overlay's image and its first address come from maria_overlay_image (data/maria_tables.c).
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/maria_kind_tables.h"
#include "data/maria_tables.h"

/* Each table's run address, in the order of MariaKindTable. */
static const uint16_t table_at[MKT_TABLES] = {
    [MKT_KIND2_WALL_AHEAD] = 0xCA6D, [MKT_KIND2_DROP_AHEAD] = 0xCAD4, [MKT_KIND2_FLOOR_AHEAD] = 0xCAD6,
    [MKT_KIND2_STEP_AHEAD] = 0xCBDD, [MKT_KIND23_SPEEDS_Y_LO] = 0xDCEF, [MKT_KIND23_SPEEDS_Y_HI] = 0xDCF8,
    [MKT_KIND23_SPEEDS_X_LO] = 0xDD01, [MKT_KIND23_SPEEDS_X_HI] = 0xDD0A, [MKT_KIND24_SPEEDS] = 0xDD74
};

uint8_t maria_kind_table8(MariaKindTable table, unsigned index)
{
    unsigned base;
    const uint8_t *image = maria_overlay_image(&base);
    unsigned address = table_at[table] + index;

    if (address < base || address - base >= 0x4000) {
        fprintf(stderr, "maria: a read outside Maria's overlay\n");
        exit(1);
    }
    return image[address - base];
}
