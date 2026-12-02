/*
 * maria_kinds_tables.c: the tables of Maria's kinds 15, 16, 22, 11, 18 and 19 objects, read from her overlay by their places
 * in it. This is the one file that knows where each lies (maria_kinds_tables.h).
 *
 * The overlay is the one data/maria_tables.c loads (16 KB run at $A000 to $DFFF); it hands it out through
 * maria_overlay_image(). A table lies at the offset its run address gives from the base.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/maria_kinds_tables.h"
#include "data/maria_tables.h"

enum { OVERLAY_BYTES = 8 * 2048 };

/* Each byte table's run address, in the enum's order. The ride speeds (2 bytes) lie inside the right-facing places' last four
   bytes: the same values serve both. */
static const uint16_t byte_at[MKT_BYTE_TABLES] = {
    [MKT_KIND15_START_PLACES] = 0xD9E5, [MKT_KIND15_RIDE_SPEEDS_HI] = 0xD9E9, [MKT_KIND15_START_PLACES_LEFT] = 0xD9ED,
    [MKT_KIND19_TARGETS_X] = 0xDBB5, [MKT_KIND19_TARGETS_Y] = 0xDBBF, [MKT_KIND19_ANIMATIONS] = 0xDBC9,
    [MKT_KIND19_WAITS] = 0xDBD3
};

static const uint16_t word_at[MKT_WORD_TABLES - MKT_KIND15_START_SPEEDS_X] = {
    [MKT_KIND15_START_SPEEDS_X - MKT_KIND15_START_SPEEDS_X] = 0xD9F5,
    [MKT_KIND15_START_SPEEDS_Y - MKT_KIND15_START_SPEEDS_X] = 0xD9FD,
    [MKT_KIND15_RAIN_PLACES - MKT_KIND15_START_SPEEDS_X] = 0xDA05
};

/* The byte at a run address of the overlay. */
static uint8_t at(unsigned address)
{
    unsigned base;
    const uint8_t *image = maria_overlay_image(&base);

    if (address < base || address - base >= OVERLAY_BYTES) {
        fprintf(stderr, "maria: a read outside Maria's overlay\n");
        exit(1);
    }
    return image[address - base];
}

uint8_t maria_kinds_table8(MariaKindsTable table, unsigned index)
{
    return at(byte_at[table] + index);
}

uint16_t maria_kinds_table16(MariaKindsTable table, unsigned index)
{
    unsigned address = word_at[table - MKT_KIND15_START_SPEEDS_X] + 2 * index;

    return (uint16_t)(at(address) | at(address + 1) << 8);
}
