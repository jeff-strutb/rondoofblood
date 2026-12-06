/*
 * stage16_boss_tables.c: the readers of stage 16's boss's tables (stage16_boss_tables.h), over the tables as the game holds them
 * (stage16_boss_data.h, written by tools/tablegen). Each reader indexes as the original's code did: an index in a byte or mask where
 * it took one, so a reader gives what the original read for every index the game can pass.
 */
#include "data/stage16_boss_data.h"
#include "data/stage16_boss_tables.h"

FrameList stage16_boss_list(Stage16BossList list)
{
    return stage16_boss_data.lists[list];
}

uint8_t stage16_boss_channel(unsigned frame_less_52) { return stage16_boss_data.channels[frame_less_52 & 0xFFu]; }
uint8_t stage16_boss_hit_time(unsigned hit) { return stage16_boss_data.hit_times[hit & 0xFFu]; }
uint8_t stage16_boss_drop_x(unsigned pick) { return stage16_boss_data.drop_xs[pick & 0x07u]; }
uint8_t stage16_boss_after_cue(unsigned count) { return stage16_boss_data.after_cues[count & 0x0Fu]; }
int16_t stage16_boss_launch_vx(unsigned facing_left) { return stage16_boss_data.launch_vxs[facing_left & 1u]; }
uint8_t stage16_boss_cycle_state(unsigned count) { return stage16_boss_data.cycle_states[count & 0x0Fu]; }
int16_t stage16_boss_hop_vx(unsigned facing_left) { return stage16_boss_data.hop_vxs[facing_left & 1u]; }
int16_t stage16_boss_walk_vx(unsigned facing_left) { return stage16_boss_data.walk_vxs[facing_left & 1u]; }
uint8_t stage16_boss_choice(unsigned count) { return stage16_boss_data.choices[count & 0x07u]; }
