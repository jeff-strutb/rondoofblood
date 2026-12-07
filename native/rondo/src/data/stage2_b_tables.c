/*
 * stage2_b_tables.c: the readers of stage 2's slice B tables (stage2_b_tables.h; the kinds of src/rondo/object/stage02_objects_d.c),
 * over the tables as the game holds them (stage2_data.h, written by tools/tablegen). Each indexes as the original's code did.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/stage2_b_tables.h"
#include "data/stage2_data.h"
#include "data/data_internal.h"

#define ENTRIES(table) (sizeof(table) / sizeof((table)[0]))

/* An index past the table's entries: the tables hold the original's own entries (tools/tablegen gen_stage2.c says where each ends
   and what the game passes), so a bigger index is a fault of the caller. */
static unsigned checked(const char *reader, unsigned index, unsigned entries)
{
    if (index >= entries) {
        fprintf(stderr, "rondo: %s: index %u is past the table's %u entries\n", reader, index, entries);
        exit(1);
    }
    return index;
}

/* The word at the argument doubled, in a byte: the table has two words (the arguments 0 and 1). */
FrameList rubble_list(uint8_t start_arg)
{
    return stage2_data.b_rubble_lists[checked("rubble_list", start_arg, ENTRIES(stage2_data.b_rubble_lists))];
}

FrameList puff_list(void)
{
    return stage2_data.b_puff_list;
}

/* The argument is the entry of the table, which has three words (the stream holds it as the entry: tools/tablegen/gen_object.c). */
FrameList picture_list(uint8_t start_arg)
{
    return stage2_data.b_picture_lists[checked("picture_list", start_arg, ENTRIES(stage2_data.b_picture_lists))];
}

uint8_t flicker_script(unsigned row)
{
    return stage2_data.b_flicker_scripts[data_index(row, 16u, __func__)];
}

uint8_t door_script(uint8_t part, unsigned character)
{
    (void)checked("door_script (character)", character, 2u);
    return stage2_data.b_door_scripts[checked("door_script", (unsigned)part * 2u + character, ENTRIES(stage2_data.b_door_scripts))];
}

/* The wave place is 0 to 15 (its caller's (level >> 1) & $0F xor $0F); the moving row is the row's low three bits. */
const Stage2WaterRow *water_wave_row(uint8_t wave, unsigned row)
{
    if (wave >= 16u) {
        fprintf(stderr, "rondo: stage 2's water has no wave place %u\n", wave);
        exit(1);
    }
    return &stage2_data.b_water_wave_rows[wave][row & 0x07u];
}

const Stage2WaterRow *water_merge_row(uint8_t wave)
{
    return &stage2_data.b_water_merge_rows[wave & 0x03u];
}

FrameList raft_list(void)
{
    return stage2_data.b_raft_list;
}

/* The bob's step runs 1 to 15 (the raft's RAFT_BOB resets at $10 before it reads). */
uint8_t raft_bob_y(uint8_t step)
{
    if (step >= 16u) {
        fprintf(stderr, "rondo: stage 2's raft has no bob step %u\n", step);
        exit(1);
    }
    return stage2_data.b_raft_bob_ys[step];
}
