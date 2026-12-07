/*
 * stage16_boss_tables.c: the readers of stage 16's boss's tables (stage16_boss_tables.h), over the tables as the game holds them
 * (stage16_boss_data.h, written by tools/tablegen). Each reader indexes as the original's code did: an index in a byte or mask where
 * it took one, so a reader gives what the original read for every index the game can pass.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/data_internal.h"
#include "data/stage16_boss_data.h"
#include "data/stage16_boss_tables.h"

/* An index a table has no entry for: one the game does not give (tools/tablegen gen_stage16.c). */
static unsigned within(unsigned index, unsigned count, const char *reader)
{
    if (index >= count) {
        fprintf(stderr, "rondo: %s: index %u, the table has %u entries\n", reader, index, count);
        exit(1);
    }
    return index;
}

FrameList stage16_boss_list(Stage16BossList list)
{
    return stage16_boss_data.lists[list];
}

uint8_t stage16_boss_channel(unsigned frame_less_52) { return stage16_boss_data.channels[within(frame_less_52, STAGE16_BOSS_CHANNELS, "stage16_boss_channel")]; }
uint8_t stage16_boss_hit_time(unsigned hit) { return stage16_boss_data.hit_times[within(hit, STAGE16_BOSS_HIT_TIMES, "stage16_boss_hit_time")]; }
uint8_t stage16_boss_drop_x(unsigned pick) { return stage16_boss_data.drop_xs[pick & 0x07u]; }
uint8_t stage16_boss_after_cue(unsigned count) { return stage16_boss_data.after_cues[data_index(count, 16u, __func__)]; }
int16_t stage16_boss_launch_vx(unsigned facing_left) { return stage16_boss_data.launch_vxs[data_index(facing_left, 2u, __func__)]; }
uint8_t stage16_boss_cycle_state(unsigned count) { return stage16_boss_data.cycle_states[data_index(count, 16u, __func__)]; }
int16_t stage16_boss_hop_vx(unsigned facing_left) { return stage16_boss_data.hop_vxs[data_index(facing_left, 2u, __func__)]; }
int16_t stage16_boss_walk_vx(unsigned facing_left) { return stage16_boss_data.walk_vxs[data_index(facing_left, 2u, __func__)]; }
uint8_t stage16_boss_choice(unsigned count) { return stage16_boss_data.choices[data_index(count, 8u, __func__)]; }
