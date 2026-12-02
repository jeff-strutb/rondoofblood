/*
 * maria_d4_tables.c: the tables of Maria's crash and item objects, read from her player overlay by their places in it. This is
 * the one file that knows where each lies (maria_d4_tables.h).
 *
 * The overlay is the 16 KB run at $A000 to $DFFF (sectors 01DD to 01E4); the foundation hands it out through
 * maria_overlay_image. A table lies at the offset its run address gives from the base.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/maria_d4_tables.h"

/* wanted (F, data/maria_tables.{c,h}): Maria's overlay as the original ran it, and the address its first byte ran at. */
const uint8_t *maria_overlay_image(unsigned *base);

enum { OVERLAY_BYTES = 8 * 2048 };

/* Each byte table's run address, in the enum's order. */
static const uint16_t byte_at[MD4_BYTE_TABLES] = {
    [MD4_CRASH0_PIECE_FRAMES] = 0xD57C, [MD4_CRASH1_SOUNDS] = 0xD305, [MD4_ITEM3_ANGLES] = 0xCF8D,
    [MD4_ITEM3_TURNS] = 0xCFC6, [MD4_KIND2_WALL_AHEAD] = 0xCA6D, [MD4_PIECE_FACINGS] = 0xD16A,
    [MD4_PIECE_VY_LO] = 0xD170, [MD4_PIECE_VY_HI] = 0xD176, [MD4_PIECE_VX] = 0xD17C,
    [MD4_ITEM8_TIMERS] = 0xD253, [MD4_ITEM8_ANGLES] = 0xD25B, [MD4_ITEM8_ANIMATIONS] = 0xD263
};

static const uint16_t word_at[MD4_WORD_TABLES - MD4_PIECE_SPEEDS_X] = {
    [MD4_PIECE_SPEEDS_X - MD4_PIECE_SPEEDS_X] = 0xCD96, [MD4_CRASH1_SIDES - MD4_PIECE_SPEEDS_X] = 0xD3CD,
    [MD4_CRASH0_PIECE_PLACES - MD4_PIECE_SPEEDS_X] = 0xD580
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

uint8_t maria_d4_table8(MariaD4Table table, unsigned index)
{
    return at(byte_at[table] + index);
}

uint16_t maria_d4_table16(MariaD4Table table, unsigned index)
{
    unsigned address = word_at[table - MD4_PIECE_SPEEDS_X] + 2 * index;

    return (uint16_t)(at(address) | at(address + 1) << 8);
}
