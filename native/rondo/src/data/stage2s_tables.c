/*
 * stage2s_tables.c: the readers of stage 2's secret route's objects' tables (stage2s_tables.h), over the tables as the game holds
 * them (stage2s_data.h, written by tools/tablegen). Each reader indexes as the original's code did: an index in a byte where it
 * took one, so a reader gives what the original read for every index the game can pass.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/stage2s_data.h"
#include "data/stage2s_tables.h"
#include "data/data_internal.h"

#define ENTRIES(table) (sizeof(table) / sizeof((table)[0]))

/* An index past the table's entries: the tables hold the original's own entries (tools/tablegen gen_stage2s.c says where each ends),
   so a bigger index is a fault of the caller. */
static unsigned checked(const char *reader, unsigned index, unsigned entries)
{
    if (index >= entries) {
        fprintf(stderr, "rondo: %s: index %u is past the table's %u entries\n", reader, index, entries);
        exit(1);
    }
    return index;
}

int16_t stage2s_follow_vx(unsigned follower, unsigned facing)
{
    (void)checked("stage2s_follow_vx (facing)", facing, 2u);
    return stage2s_data.follow_vxs[checked("stage2s_follow_vx", follower * 2u + facing, ENTRIES(stage2s_data.follow_vxs))];
}

uint8_t stage2s_aim_step(bool negative)
{
    return stage2s_data.aim_steps[negative ? 1 : 0];
}

int16_t stage2s_bouncer_launch_vx(unsigned facing_left)
{
    return stage2s_data.bouncer_launch_vxs[checked("stage2s_bouncer_launch_vx", facing_left, ENTRIES(stage2s_data.bouncer_launch_vxs))];
}

/* A word by the facing. */
int16_t stage2s_bouncer_vx_after(unsigned facing_left)
{
    return stage2s_data.bouncer_vx_afters[checked("stage2s_bouncer_vx_after", facing_left, ENTRIES(stage2s_data.bouncer_vx_afters))];
}

FrameList stage2s_bouncer_list(void)
{
    return stage2s_data.bouncer_list;
}

int16_t stage2s_bouncer_vx(unsigned pick)
{
    return stage2s_data.bouncer_vxs[data_index(pick, 16u, __func__)];
}

int16_t stage2s_bouncer_vy(unsigned pick)
{
    return stage2s_data.bouncer_vys[data_index(pick, 8u, __func__)];
}

FrameList stage2s_bouncer_fall_list(void)
{
    return stage2s_data.bouncer_fall_list;
}

FrameList stage2s_bouncer_end_list(void)
{
    return stage2s_data.bouncer_end_list;
}

FrameList stage2s_struck_list(void)
{
    return stage2s_data.struck_list;
}

int16_t stage2s_launch_vx(unsigned facing_left)
{
    return stage2s_data.launch_vxs[checked("stage2s_launch_vx", facing_left, ENTRIES(stage2s_data.launch_vxs))];
}

int16_t stage2s_launch_vx_after(unsigned facing_left)
{
    return stage2s_data.launch_vxs_after[checked("stage2s_launch_vx_after", facing_left, ENTRIES(stage2s_data.launch_vxs_after))];
}

FrameList stage2s_fall_list(void)
{
    return stage2s_data.fall_list;
}

/* A byte at twice the side: held as the speed with the byte in both halves. */
int16_t stage2s_turn_speed(unsigned side)
{
    return stage2s_data.turn_speeds[checked("stage2s_turn_speed", side, ENTRIES(stage2s_data.turn_speeds))];
}

FrameList stage2s_run_list(void)
{
    return stage2s_data.run_list;
}

/* Four bytes a fling at four times the pick (0 to 7), in a byte. */
Stage2sSpeed stage2s_fling(unsigned pick)
{
    return stage2s_data.flings[data_index(pick, 8u, __func__)];
}

/* ---- the boss ---- */

FrameList stage2s_boss_list(Stage2sBossList list)
{
    return stage2s_data.boss_lists[list];
}

uint8_t stage2s_boss_frame_list(uint8_t frame_less_one)
{
    return stage2s_data.boss_frame_lists[checked("stage2s_boss_frame_list", frame_less_one, ENTRIES(stage2s_data.boss_frame_lists))];
}

/* A byte at twice the facing: held as the speed with the byte in both halves. */
int16_t stage2s_boss_walk_speed(unsigned facing_left)
{
    return stage2s_data.boss_walk_speeds[checked("stage2s_boss_walk_speed", facing_left, ENTRIES(stage2s_data.boss_walk_speeds))];
}

/* A word by the facing. */
int16_t stage2s_boss_jump_vx(unsigned facing_left)
{
    return stage2s_data.boss_jump_vxs[checked("stage2s_boss_jump_vx", facing_left, ENTRIES(stage2s_data.boss_jump_vxs))];
}

/* The original masks here: object/enemies_l8_st15.c:757 (the attack count is masked to its low three bits). */
uint8_t stage2s_boss_attack_pick(unsigned count)
{
    return stage2s_data.boss_attack_picks[count & 7u];
}

/* Steps 0 to 2: the loop over STAGE2S_BOSS_ATTR_STEPS (object/stage2s_boss.c). */
uint8_t stage2s_boss_attr_count(unsigned step)
{
    return stage2s_data.boss_attr_counts[data_index(step, STAGE2S_BOSS_ATTR_STEPS, __func__)];
}

uint8_t stage2s_boss_attr(unsigned step)
{
    return stage2s_data.boss_attrs[data_index(step, STAGE2S_BOSS_ATTR_STEPS, __func__)];
}

/* Throws 0 to 7: the loop over STAGE2S_BOSS_THROWS (object/stage2s_boss.c). */
uint8_t stage2s_boss_throw_count(unsigned throw)
{
    return stage2s_data.boss_throw_counts[data_index(throw, STAGE2S_BOSS_THROWS, __func__)];
}

int16_t stage2s_boss_throw_vx(unsigned throw)
{
    return stage2s_data.boss_throw_speeds[data_index(throw, STAGE2S_BOSS_THROWS, __func__)].vx;
}

int16_t stage2s_boss_throw_vy(unsigned throw)
{
    return stage2s_data.boss_throw_speeds[data_index(throw, STAGE2S_BOSS_THROWS, __func__)].vy;
}

/* Patterns 0 to 26 and words 0 to 63: the loops of object/stage2s_boss.c dissolve. */
TileWord stage2s_boss_pattern_word(unsigned pattern, unsigned word)
{
    return stage2s_data.boss_patterns[data_index(pattern, STAGE2S_BOSS_PATTERNS, __func__)][data_index(word, STAGE2S_BOSS_PATTERN_WORDS, __func__)];
}
