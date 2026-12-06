/*
 * lob_tables.c: the lob's and the faller's tables (lob_tables.h), over the tables as the game holds them (lob_data.h, written by
 * tools/tablegen), by the overlay the caller names. Each indexes as the original's code did: an index in a byte where it took one.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/lob_data.h"
#include "data/lob_tables.h"

static const LobTables *tables(ObjectOverlay overlay)
{
    if ((unsigned)overlay >= OBJECT_OVERLAYS || !lob_tables[overlay]) {
        fprintf(stderr, "rondo: overlay %u has no lob tables\n", (unsigned)overlay);
        exit(1);
    }
    return lob_tables[overlay];
}

/* A word at twice the distance step in a byte. */
int16_t lob_speed(ObjectOverlay overlay, unsigned distance_step)
{
    return tables(overlay)->speeds[distance_step & 0x7Fu];
}

FrameList lob_list(ObjectOverlay overlay)
{
    return tables(overlay)->list;
}

/* A list's address, a word at twice the pick in a byte: only the picks the game gives have a list (tools/tablegen/gen_lob.c). */
FrameList lob_fall_list(ObjectOverlay overlay, unsigned pick)
{
    FrameList list = tables(overlay)->fall_lists[pick & 0x7Fu];

    if (!list) {
        fprintf(stderr, "rondo: overlay %u has no faller list %u\n", (unsigned)overlay, pick & 0x7Fu);
        exit(1);
    }
    return list;
}
