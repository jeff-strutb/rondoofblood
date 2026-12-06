/*
 * stage2s_tables.c: the readers of stage 2's secret route's objects' tables (stage2s_tables.h), over the tables as the game holds
 * them (stage2s_data.h, written by tools/tablegen). Each reader indexes as the original's code did: an index in a byte where it
 * took one, so a reader gives what the original read for every index the game can pass.
 */
#include "data/stage2s_data.h"
#include "data/stage2s_tables.h"

int16_t stage2s_follow_vx(unsigned place)
{
    return stage2s_data.follow_vxs[place & 0xFFu];
}

uint8_t stage2s_aim_step(bool negative)
{
    return stage2s_data.aim_steps[negative ? 1 : 0];
}

int16_t stage2s_bouncer_launch_vx(unsigned facing_left)
{
    return stage2s_data.bouncer_launch_vxs[facing_left & 0xFFu];
}

/* A word at twice the facing, in a byte. */
int16_t stage2s_bouncer_vx_after(unsigned facing_left)
{
    return stage2s_data.bouncer_vx_afters[facing_left & 0x7Fu];
}

FrameList stage2s_bouncer_list(void)
{
    return stage2s_data.bouncer_list;
}

int16_t stage2s_bouncer_vx(unsigned pick)
{
    return stage2s_data.bouncer_vxs[pick & 0x0Fu];
}

int16_t stage2s_bouncer_vy(unsigned pick)
{
    return stage2s_data.bouncer_vys[pick & 0x07u];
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
    return stage2s_data.launch_vxs[facing_left & 0xFFu];
}

int16_t stage2s_launch_vx_after(unsigned facing_left)
{
    return stage2s_data.launch_vxs_after[facing_left & 0xFFu];
}

FrameList stage2s_fall_list(void)
{
    return stage2s_data.fall_list;
}

/* A byte at twice the side, in a byte: held as the speed with the byte in both halves. */
int16_t stage2s_turn_speed(unsigned side)
{
    return stage2s_data.turn_speeds[side & 0x7Fu];
}

FrameList stage2s_run_list(void)
{
    return stage2s_data.run_list;
}

/* Four bytes a fling at four times the pick (0 to 7), in a byte. */
Stage2sSpeed stage2s_fling(unsigned pick)
{
    return stage2s_data.flings[pick & 7u];
}

/* ---- the boss ---- */

FrameList stage2s_boss_list(Stage2sBossList list)
{
    return stage2s_data.boss_lists[list];
}

uint8_t stage2s_boss_frame_list(uint8_t frame_less_one)
{
    return stage2s_data.boss_frame_lists[frame_less_one];
}

/* A byte at twice the facing, in a byte: held as the speed with the byte in both halves. */
int16_t stage2s_boss_walk_speed(unsigned facing_left)
{
    return stage2s_data.boss_walk_speeds[facing_left & 0x7Fu];
}

/* A word at twice the facing, in a byte. */
int16_t stage2s_boss_jump_vx(unsigned facing_left)
{
    return stage2s_data.boss_jump_vxs[facing_left & 0x7Fu];
}

uint8_t stage2s_boss_attack_pick(unsigned count)
{
    return stage2s_data.boss_attack_picks[count & 7u];
}

/* Steps 0 to 2: the loop over STAGE2S_BOSS_ATTR_STEPS (object/stage2s_boss.c). */
uint8_t stage2s_boss_attr_count(unsigned step)
{
    return stage2s_data.boss_attr_counts[step % STAGE2S_BOSS_ATTR_STEPS];
}

uint8_t stage2s_boss_attr(unsigned step)
{
    return stage2s_data.boss_attrs[step % STAGE2S_BOSS_ATTR_STEPS];
}

/* Throws 0 to 7: the loop over STAGE2S_BOSS_THROWS (object/stage2s_boss.c). */
uint8_t stage2s_boss_throw_count(unsigned throw)
{
    return stage2s_data.boss_throw_counts[throw % STAGE2S_BOSS_THROWS];
}

int16_t stage2s_boss_throw_vx(unsigned throw)
{
    return stage2s_data.boss_throw_speeds[throw % STAGE2S_BOSS_THROWS].vx;
}

int16_t stage2s_boss_throw_vy(unsigned throw)
{
    return stage2s_data.boss_throw_speeds[throw % STAGE2S_BOSS_THROWS].vy;
}

/* Patterns 0 to 26 and words 0 to 63: the loops of object/stage2s_boss.c dissolve. */
TileWord stage2s_boss_pattern_word(unsigned pattern, unsigned word)
{
    return stage2s_data.boss_patterns[pattern % STAGE2S_BOSS_PATTERNS][word % STAGE2S_BOSS_PATTERN_WORDS];
}
