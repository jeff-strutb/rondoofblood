/*
 * stage4s_tables.c: the readers of stage 4's secret route's objects' tables (stage4s_tables.h), over the tables as the game holds
 * them (stage4s_data.h, written by tools/tablegen). Each reader indexes as the original's code did: an index in a byte where it
 * took one, so a reader gives what the original read for every index the game can pass.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/stage4s_data.h"
#include "data/stage4s_tables.h"

/* A list a number or index reaches that the tables have none for: one the game never gives (tools/tablegen gen_stage4s.c names the
   ones each table is written for). */
static FrameList present(FrameList list, const char *what, unsigned index)
{
    if (!list) {
        fprintf(stderr, "rondo: stage 4's secret route has no %s list %u\n", what, index);
        exit(1);
    }
    return list;
}

FrameList stage4s_faller_list(void)
{
    return stage4s_data.faller_list;
}

FrameList stage4s_waker_list(bool beaten)
{
    return stage4s_data.waker_lists[beaten ? 1 : 0];
}

FrameList stage4s_waker_fall_list(void)
{
    return stage4s_data.waker_fall_list;
}

/* A word at twice the number, in a byte. */
int16_t stage4s_shard_vx(unsigned n)
{
    return stage4s_data.shard_vxs[n & 0x7Fu];
}

uint8_t stage4s_shard_wait(unsigned n)
{
    return stage4s_data.shard_waits[n & 0xFFu];
}

uint8_t stage4s_echo_lag(unsigned n)
{
    return stage4s_data.echo_lags[n & 0xFFu];
}

uint8_t stage4s_echo_lag_shadow(unsigned n)
{
    return stage4s_data.echo_lag_shadows[n & 0xFFu];
}

/* The list the word at twice the number, in a byte, names. */
FrameList stage4s_echo_list(unsigned n)
{
    return present(stage4s_data.echo_lists[n & 0x7Fu], "echo", n & 0x7Fu);
}

/* Four bytes a frame at four times (frame less 1), in a byte. */
Stage4sHitbox stage4s_boss_hitbox(uint8_t frame_less_one)
{
    return stage4s_data.boss_hitboxes[frame_less_one & 0x3Fu];
}

Stage4sHitbox stage4s_follower_hitbox(uint8_t frame_less_one)
{
    return stage4s_data.follower_hitboxes[frame_less_one & 0x3Fu];
}

/* Two bytes a bobber at twice the number, in a byte. */
int16_t stage4s_bobber_vx(unsigned n)
{
    return stage4s_data.bobbers[n & 0x7Fu].vx;
}

uint8_t stage4s_bobber_wait(unsigned n)
{
    return stage4s_data.bobbers[n & 0x7Fu].wait;
}

/* Four bytes a piece at four times the number, in a byte. */
Stage4sSpeed stage4s_thrown_speed(unsigned n)
{
    return stage4s_data.thrown_speeds[n & 0x3Fu];
}

FrameList stage4s_thrown_list(void)
{
    return stage4s_data.thrown_list;
}

/* ---- the boss ---- */

/* The list the word at twice the index, in a byte, names. */
FrameList stage4s_boss_list(unsigned index)
{
    return present(stage4s_data.boss_lists[index & 0x7Fu], "boss", index & 0x7Fu);
}

bool stage4s_boss_faces_player(uint8_t state)
{
    return stage4s_data.boss_faces_player[state] != 0;
}

bool stage4s_boss_stunnable(uint8_t state)
{
    return stage4s_data.boss_stunnable[state] != 0;
}

/* Helpers 0 to 4: slots $11 to $15 less $11 (object/stage4s_boss.c). */
uint8_t stage4s_boss_helper_kind(unsigned n)
{
    return stage4s_data.boss_helper_kinds[n % STAGE4S_HELPERS];
}

int16_t stage4s_boss_walk_vx(unsigned direction)
{
    return stage4s_data.boss_walk_vxs[direction & 0xFFu];
}

uint8_t stage4s_boss_move_wait(unsigned count)
{
    return stage4s_data.boss_move_waits[count & 0x03u];
}

uint8_t stage4s_boss_move_pick(uint8_t row_and_random)
{
    return stage4s_data.boss_move_picks[row_and_random];
}

uint8_t stage4s_boss_move_state(unsigned pick)
{
    return stage4s_data.boss_move_states[pick & 0xFFu];
}

Stage4sSpeed stage4s_boss_flight(unsigned pick)
{
    return stage4s_data.boss_flights[pick & 7u];
}

uint8_t stage4s_boss_bounce_pick(unsigned random)
{
    return stage4s_data.boss_bounce_picks[random & 0x0Fu];
}

int16_t stage4s_boss_return_vx(unsigned left_half)
{
    return stage4s_data.boss_return_vxs[left_half & 1u];
}

uint16_t stage4s_boss_swoop_speed(unsigned pick)
{
    return stage4s_data.boss_swoop_speeds[pick & 3u];
}

int16_t stage4s_boss_dash_vx(unsigned facing_left)
{
    return stage4s_data.boss_dash_vxs[facing_left & 1u];
}

int16_t stage4s_boss_dash_slow(unsigned facing_left)
{
    return stage4s_data.boss_dash_slows[facing_left & 1u];
}

int16_t stage4s_boss_struck_vx(unsigned side)
{
    return stage4s_data.boss_struck_vxs[side & 1u];
}

/* Entries 0 to 30, even (a multiple of 4 from the step's place, plus 0 or 2), and words 0 to 63 (a row's low nibble plus sixteen
   a quarter): the loops of object/stage4s_boss.c erase. */
TileWord stage4s_boss_erase_word(unsigned table, unsigned entry, unsigned word, bool *present_out)
{
    const Stage4sErase *e = &stage4s_data.boss_erase[table ? 1 : 0][(entry >> 1) % STAGE4S_ERASE_ENTRIES][word % STAGE4S_ERASE_WORDS];

    *present_out = e->present != 0;
    return e->at;
}
