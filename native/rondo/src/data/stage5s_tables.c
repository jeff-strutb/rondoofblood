/*
 * stage5s_tables.c: the readers of stage 5's secret route's objects' tables (stage5s_tables.h), over the tables as the game holds
 * them (stage5s_data.h, written by tools/tablegen). Each reader indexes as the original's code did: an index in a byte where it
 * took one, so a reader gives what the original read for every index the game can pass.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/stage5s_data.h"
#include "data/stage5s_tables.h"

/* A list a phase reaches that the tables have none for: one the game never gives (tools/tablegen gen_stage5s.c names the phases the
   swimmer has). */
static FrameList present(FrameList list, const char *what, unsigned index)
{
    if (!list) {
        fprintf(stderr, "rondo: stage 5's secret route has no %s list %u\n", what, index);
        exit(1);
    }
    return list;
}

FrameList stage5s_list(Stage5sList list)
{
    return stage5s_data.lists[list];
}

Stage5sList stage5s_standing_list(uint8_t boss_state)
{
    return stage5s_data.standing_is_b[boss_state] == 0 ? S5_LIST_STANDING_A : S5_LIST_STANDING_B;
}

uint16_t stage5s_shake(unsigned phase)
{
    return stage5s_data.shakes[phase & 3u];
}

/* Two bytes a start argument, at twice it in a byte. */
int16_t stage5s_waker_vx(unsigned arg)
{
    return stage5s_data.waker_steps[arg & 0x7Fu].vx;
}

int16_t stage5s_waker_vy(unsigned arg)
{
    return stage5s_data.waker_steps[arg & 0x7Fu].vy;
}

/* Four bytes a start argument, at four times it in a byte. */
Stage5sSwing stage5s_waker_swing(unsigned arg)
{
    return stage5s_data.waker_swings[arg & 0x3Fu];
}

int16_t stage5s_spark_vx(unsigned facing_left)
{
    return stage5s_data.spark_vxs[facing_left & 0xFFu];
}

Stage5sHitbox stage5s_follower_hitbox(uint8_t frame_less_five)
{
    return stage5s_data.follower_hitboxes[frame_less_five & 0x3Fu];
}

uint8_t stage5s_bubble_wait(unsigned n)
{
    return stage5s_data.bubble_waits[n & 0xFFu];
}

uint8_t stage5s_tail_wait(unsigned n)
{
    return stage5s_data.tail_waits[n & 0xFFu];
}

uint16_t stage5s_tail_turn(unsigned step)
{
    return stage5s_data.tail_turns[step & 7u];
}

int16_t stage5s_tail_lead_vx(unsigned facing_left)
{
    return stage5s_data.tail_lead_vxs[facing_left & 0xFFu];
}

/* Four bytes a part at four times the part, in a byte. */
Stage5sSpeed stage5s_tail_fall(unsigned n)
{
    return stage5s_data.tail_falls[n & 0x3Fu];
}

int16_t stage5s_drop_vx(unsigned facing_left)
{
    return stage5s_data.drop_vxs[facing_left & 0xFFu];
}

uint8_t stage5s_bit_wait(unsigned n)
{
    return stage5s_data.bit_waits[n & 0xFFu];
}

/* Two bytes a shard at twice the shard, in a byte. */
int16_t stage5s_shard_step_x(unsigned n)
{
    return stage5s_data.shard_steps[n & 0x7Fu].vx;
}

int16_t stage5s_shard_step_y(unsigned n)
{
    return stage5s_data.shard_steps[n & 0x7Fu].vy;
}

/* Four bytes a shard at four times the shard, in a byte. */
Stage5sSpeed stage5s_shard_speed(unsigned n)
{
    return stage5s_data.shard_speeds[n & 0x3Fu];
}

Stage5sSpeed stage5s_scatter_speed(unsigned pick)
{
    return stage5s_data.scatter_speeds[pick & 0x0Fu];
}

/* The list the word at twice the phase, in a byte, names. */
FrameList stage5s_swimmer_list(unsigned phase)
{
    return present(stage5s_data.swimmer_lists[phase & 0x7Fu], "swimmer", phase & 0x7Fu);
}

/* A word at four times the phase plus twice the facing, in a byte. */
int16_t stage5s_swimmer_vx(unsigned phase, unsigned facing_left)
{
    return stage5s_data.swimmer_vxs[(((phase << 2) + (facing_left << 1)) & 0xFFu) >> 1];
}

/* ---- the boss ---- */

FrameList stage5s_boss_list(Stage5sBossList list)
{
    return stage5s_data.boss_lists[list];
}

uint8_t stage5s_boss_faces(uint8_t state)
{
    return stage5s_data.boss_faces[state];
}

uint8_t stage5s_boss_hit_row(uint8_t state)
{
    return stage5s_data.boss_hit_rows[state];
}

uint8_t stage5s_boss_hit_state(uint8_t row)
{
    return stage5s_data.boss_hit_states[row];
}

uint8_t stage5s_boss_health_mark(unsigned passed)
{
    return stage5s_data.boss_health_marks[passed & 0xFFu];
}

uint8_t stage5s_boss_health_state(unsigned passed)
{
    return stage5s_data.boss_health_states[passed & 0xFFu];
}

Stage5sHitbox stage5s_boss_hitbox(uint8_t frame_less_five)
{
    return stage5s_data.boss_hitboxes[frame_less_five & 0x3Fu];
}

/* A pair a random bit: the state, then the sound. */
uint8_t stage5s_boss_move_state(unsigned pick)
{
    return stage5s_data.boss_moves[pick & 1u].first;
}

uint8_t stage5s_boss_move_sound(unsigned pick)
{
    return stage5s_data.boss_moves[pick & 1u].second;
}

uint8_t stage5s_boss_move_wait(unsigned pick)
{
    return stage5s_data.boss_move_waits[pick & 3u];
}

/* Indices 0 to 21: the loops of object/stage5s_boss.c spit_scripts. */
uint8_t stage5s_boss_spit_timer(unsigned index)
{
    return stage5s_data.boss_spit_timers[index % STAGE5S_SPIT_TIMERS];
}

uint8_t stage5s_boss_swim_pick(unsigned pick)
{
    return stage5s_data.boss_swim_picks[pick & 0x0Fu];
}

int16_t stage5s_boss_swim_vx(unsigned pick)
{
    return stage5s_data.boss_swim_vxs[pick & 3u];
}

uint16_t stage5s_boss_wave_speed(unsigned wave)
{
    return stage5s_data.boss_waves[wave & 3u].speed;
}

uint16_t stage5s_boss_wave_step(unsigned wave)
{
    return stage5s_data.boss_waves[wave & 3u].step;
}

/* Throws 0 to 7: the loop over STAGE5S_BOSS_THROWS (object/stage5s_boss.c). */
uint8_t stage5s_boss_throw_count(unsigned n)
{
    return stage5s_data.boss_throw_counts[n % STAGE5S_BOSS_THROWS];
}

int16_t stage5s_boss_throw_vx(unsigned n)
{
    return stage5s_data.boss_throw_speeds[n % STAGE5S_BOSS_THROWS].vx;
}

int16_t stage5s_boss_throw_vy(unsigned n)
{
    return stage5s_data.boss_throw_speeds[n % STAGE5S_BOSS_THROWS].vy;
}
