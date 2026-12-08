/*
 * stage5s_tables.c: the readers of stage 5's secret route's objects' tables (stage5s_tables.h), over the tables as the game holds
 * them (stage5s_data.h, written by tools/tablegen). Each reader indexes as the original's code did: an index in a byte where it
 * took one, so a reader gives what the original read for every index the game can pass.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/stage5s_data.h"
#include "data/stage5s_tables.h"
#include "data/data_internal.h"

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

/* An index past the end of the table the reader reads: the original read the bytes after the table, which are another table's or
   code; no object of the game does (the limit is the table's own extent in the original's overlay, STAGE5S_* in stage5s_data.h). */
static unsigned inside(unsigned index, unsigned count, const char *reader)
{
    if (index >= count) {
        fprintf(stderr, "rondo: %s: index %u, the table has %u entries\n", reader, index, count);
        exit(1);
    }
    return index;
}

FrameList stage5s_list(Stage5sList list)
{
    return stage5s_data.lists[list];
}

Stage5sList stage5s_standing_list(uint8_t boss_state)
{
    return stage5s_data.standing_is_b[inside(boss_state, STAGE5S_STANDING_STATES, __func__)] == 0 ? S5_LIST_STANDING_A : S5_LIST_STANDING_B;
}

uint16_t stage5s_shake(unsigned phase)
{
    return stage5s_data.shakes[data_index(phase, 4u, __func__)];
}

/* Two bytes a start argument, at twice it in a byte. */
int16_t stage5s_waker_vx(unsigned arg)
{
    return stage5s_data.waker_steps[inside(arg, STAGE5S_WAKER_STEPS, __func__)].vx;
}

int16_t stage5s_waker_vy(unsigned arg)
{
    return stage5s_data.waker_steps[inside(arg, STAGE5S_WAKER_STEPS, __func__)].vy;
}

/* Four bytes a start argument, at four times it in a byte. */
Stage5sSwing stage5s_waker_swing(unsigned arg)
{
    return stage5s_data.waker_swings[inside(arg, STAGE5S_WAKER_SWINGS, __func__)];
}

int16_t stage5s_spark_vx(unsigned facing_left)
{
    return stage5s_data.spark_vxs[inside(facing_left, STAGE5S_SPARK_VXS, __func__)];
}

/* The follower's hit box (FollowPlayerHitbox, @routine 09EB:7A4): its row offset is (frame - 5) << 2 in a byte, so the row is the frame less 5
   within 64 rows; the table has 33 ($BC8B to $BD0F, SubStepPickup09EC511's code follows), a row past them is code bytes there. */
Stage5sHitbox stage5s_follower_hitbox(uint8_t frame_less_five)
{
    return stage5s_data.follower_hitboxes[inside(frame_less_five & 0x3Fu, STAGE5S_FOLLOWER_HITBOXES, __func__)];
}

uint8_t stage5s_bubble_wait(unsigned n)
{
    return stage5s_data.bubble_waits[inside(n, STAGE5S_BUBBLE_WAITS, __func__)];
}

uint8_t stage5s_tail_wait(unsigned n)
{
    return stage5s_data.tail_waits[inside(n, STAGE5S_TAIL_WAITS, __func__)];
}

uint16_t stage5s_tail_turn(unsigned step)
{
    return stage5s_data.tail_turns[data_index(step, 8u, __func__)];
}

int16_t stage5s_tail_lead_vx(unsigned facing_left)
{
    return stage5s_data.tail_lead_vxs[inside(facing_left, STAGE5S_TAIL_LEAD_VXS, __func__)];
}

/* Four bytes a part in the original. */
Stage5sSpeed stage5s_tail_fall(unsigned n)
{
    return stage5s_data.tail_falls[inside(n, STAGE5S_TAIL_FALLS, __func__)];
}

int16_t stage5s_drop_vx(unsigned facing_left)
{
    return stage5s_data.drop_vxs[inside(facing_left, STAGE5S_DROP_VXS, __func__)];
}

uint8_t stage5s_bit_wait(unsigned n)
{
    return stage5s_data.bit_waits[inside(n, STAGE5S_BIT_WAITS, __func__)];
}

/* Two bytes a shard in the original. */
int16_t stage5s_shard_step_x(unsigned n)
{
    return stage5s_data.shard_steps[inside(n, STAGE5S_SHARD_STEPS, __func__)].vx;
}

int16_t stage5s_shard_step_y(unsigned n)
{
    return stage5s_data.shard_steps[inside(n, STAGE5S_SHARD_STEPS, __func__)].vy;
}

/* Four bytes a shard in the original. */
Stage5sSpeed stage5s_shard_speed(unsigned n)
{
    return stage5s_data.shard_speeds[inside(n, STAGE5S_SHARD_SPEEDS, __func__)];
}

Stage5sSpeed stage5s_scatter_speed(unsigned pick)
{
    return stage5s_data.scatter_speeds[data_index(pick, 16u, __func__)];
}

/* The list the word at twice the phase names. */
FrameList stage5s_swimmer_list(unsigned phase)
{
    return present(stage5s_data.swimmer_lists[inside(phase, STAGE5S_SWIMMER_PHASES, __func__)], "swimmer", phase);
}

/* A word at four times the phase plus twice the facing in the original. */
int16_t stage5s_swimmer_vx(unsigned phase, unsigned facing_left)
{
    return stage5s_data.swimmer_vxs[inside(((phase << 2) + (facing_left << 1)) >> 1, STAGE5S_SWIMMER_VXS, __func__)];
}

/* ---- the boss ---- */

FrameList stage5s_boss_list(Stage5sBossList list)
{
    return stage5s_data.boss_lists[list];
}

uint8_t stage5s_boss_faces(uint8_t state)
{
    return stage5s_data.boss_faces[inside(state, STAGE5S_BOSS_FACES, __func__)];
}

uint8_t stage5s_boss_hit_row(uint8_t state)
{
    return stage5s_data.boss_hit_rows[inside(state, STAGE5S_BOSS_HIT_ROWS, __func__)];
}

uint8_t stage5s_boss_hit_state(uint8_t row)
{
    return stage5s_data.boss_hit_states[inside(row, STAGE5S_BOSS_HIT_STATES, __func__)];
}

uint8_t stage5s_boss_health_mark(unsigned passed)
{
    return stage5s_data.boss_health_marks[inside(passed, STAGE5S_BOSS_HEALTH_MARKS, __func__)];
}

uint8_t stage5s_boss_health_state(unsigned passed)
{
    return stage5s_data.boss_health_states[inside(passed, STAGE5S_BOSS_HEALTH_STATES, __func__)];
}

/* The boss's hit box (SetHitboxFromFrameFive, @routine 09EA:60E): its row offset is (frame - 5) << 2 in a byte, so the row is the frame less 5
   within 64 rows: frame 0 (the boss's first frame, before its record is loaded) is row 59. The boss's table has 30 rows ($BC13 to $BC8B) and
   the follower's table follows at $BC8B, so rows 30 to 62 are the follower's rows 0 to 32; row 63 is past it. */
Stage5sHitbox stage5s_boss_hitbox(uint8_t frame_less_five)
{
    unsigned row = frame_less_five & 0x3Fu;

    if (row < STAGE5S_BOSS_HITBOXES)
        return stage5s_data.boss_hitboxes[row];
    return stage5s_data.follower_hitboxes[inside(row - STAGE5S_BOSS_HITBOXES, STAGE5S_FOLLOWER_HITBOXES, __func__)];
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
    return stage5s_data.boss_move_waits[data_index(pick, 4u, __func__)];
}

/* Indices 0 to 21: the loops of object/stage5s_boss.c spit_scripts. */
uint8_t stage5s_boss_spit_timer(unsigned index)
{
    return stage5s_data.boss_spit_timers[data_index(index, STAGE5S_SPIT_TIMERS, __func__)];
}

uint8_t stage5s_boss_swim_pick(unsigned pick)
{
    return stage5s_data.boss_swim_picks[data_index(pick, 16u, __func__)];
}

int16_t stage5s_boss_swim_vx(unsigned pick)
{
    return stage5s_data.boss_swim_vxs[data_index(pick, 4u, __func__)];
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
    return stage5s_data.boss_throw_counts[data_index(n, STAGE5S_BOSS_THROWS, __func__)];
}

int16_t stage5s_boss_throw_vx(unsigned n)
{
    return stage5s_data.boss_throw_speeds[data_index(n, STAGE5S_BOSS_THROWS, __func__)].vx;
}

int16_t stage5s_boss_throw_vy(unsigned n)
{
    return stage5s_data.boss_throw_speeds[data_index(n, STAGE5S_BOSS_THROWS, __func__)].vy;
}
