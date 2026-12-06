/*
 * stage2_b_tables.c: the readers of stage 2's slice B tables (stage2_b_tables.h; the kinds of src/rondo/object/stage02_objects_d.c),
 * over the tables as the game holds them (stage2_data.h, written by tools/tablegen). Each indexes as the original's code did.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/stage2_b_tables.h"
#include "data/stage2_data.h"

/* A list a start argument reaches that the tables have none for: an argument no object of stage 2 has (tools/tablegen
   gen_stage2.c names the arguments each list is written for). */
static FrameList present(FrameList list, const char *what, unsigned index)
{
    if (!list) {
        fprintf(stderr, "rondo: stage 2 has no %s list %u\n", what, index);
        exit(1);
    }
    return list;
}

/* The word at the argument doubled, in a byte. */
FrameList rubble_list(uint8_t start_arg)
{
    return present(stage2_data.b_rubble_lists[start_arg & 0x7Fu], "rubble", start_arg & 0x7Fu);
}

FrameList puff_list(void)
{
    return stage2_data.b_puff_list;
}

FrameList picture_list(uint8_t start_arg)
{
    return present(stage2_data.b_picture_lists[start_arg], "picture", start_arg);
}

uint8_t flicker_script(unsigned row)
{
    return stage2_data.b_flicker_scripts[row & 0x0Fu];
}

uint8_t door_script(uint8_t row)
{
    return stage2_data.b_door_scripts[row];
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
