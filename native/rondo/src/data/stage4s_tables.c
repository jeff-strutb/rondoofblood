/*
 * stage4s_tables.c: the readers of stage 4's secret route's objects' tables (stage4s_tables.h), over the tables as the game holds
 * them (stage4s_data.h, written by tools/tablegen). Each reader indexes as the original's code did: an index in a byte where it
 * took one, so a reader gives what the original read for every index the game can pass.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/stage4s_data.h"
#include "data/stage4s_tables.h"
#include "data/data_internal.h"

#define ENTRIES(table) (sizeof(table) / sizeof((table)[0]))

/* An index past the table's entries: the tables hold the original's own entries (tools/tablegen gen_stage4s.c says where each ends),
   so a bigger index is a fault of the caller. */
static unsigned checked(const char *reader, unsigned index, unsigned entries)
{
    if (index >= entries) {
        fprintf(stderr, "rondo: %s: index %u is past the table's %u entries\n", reader, index, entries);
        exit(1);
    }
    return index;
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

int16_t stage4s_shard_vx(unsigned n)
{
    return stage4s_data.shard_vxs[checked("stage4s_shard_vx", n, ENTRIES(stage4s_data.shard_vxs))];
}

uint8_t stage4s_shard_wait(unsigned n)
{
    return stage4s_data.shard_waits[checked("stage4s_shard_wait", n, ENTRIES(stage4s_data.shard_waits))];
}

uint8_t stage4s_echo_lag(unsigned n)
{
    return stage4s_data.echo_lags[checked("stage4s_echo_lag", n, ENTRIES(stage4s_data.echo_lags))];
}

uint8_t stage4s_echo_lag_shadow(unsigned n)
{
    return stage4s_data.echo_lag_shadows[checked("stage4s_echo_lag_shadow", n, ENTRIES(stage4s_data.echo_lag_shadows))];
}

FrameList stage4s_echo_list(unsigned n)
{
    return stage4s_data.echo_lists[checked("stage4s_echo_list", n, ENTRIES(stage4s_data.echo_lists))];
}

/* The boss's hit box: four bytes a frame, by the frame less 1. The original takes the row's offset as (frame - 1) << 2 in a byte
   (SetHitBoxFromFrameTable, @routine 088A:63F: y = (uint8_t)((uint8_t)(frame - 1) << 2)), so the row is the frame less 1 within 64
   rows: frame 0 (the boss's first frame, before its record is loaded) is row 63. The boss's table has 58 rows ($B8F7 to $B9DF) and the
   follower's table follows at $B9DF, so rows 58 to 63 are the follower's rows 0 to 5. */
Stage4sHitbox stage4s_boss_hitbox(uint8_t frame_less_one)
{
    unsigned row = frame_less_one & 0x3Fu;
    unsigned boss_rows = ENTRIES(stage4s_data.boss_hitboxes);

    if (row < boss_rows)
        return stage4s_data.boss_hitboxes[row];
    return stage4s_data.follower_hitboxes[checked("stage4s_boss_hitbox (a row of the follower's table)", row - boss_rows,
                                                  ENTRIES(stage4s_data.follower_hitboxes))];
}

/* The follower's hit box: the same byte offset (FollowSlot10WithHitBox, @routine 088B:7AF), from $B9DF. Its table has 58 rows
   ($B9DF to $BAC7); a row past them is the first boss list's bytes there, which are no hit box. */
Stage4sHitbox stage4s_follower_hitbox(uint8_t frame_less_one)
{
    return stage4s_data.follower_hitboxes[checked("stage4s_follower_hitbox", frame_less_one & 0x3Fu, ENTRIES(stage4s_data.follower_hitboxes))];
}

int16_t stage4s_bobber_vx(unsigned n)
{
    return stage4s_data.bobbers[checked("stage4s_bobber_vx", n, ENTRIES(stage4s_data.bobbers))].vx;
}

uint8_t stage4s_bobber_wait(unsigned n)
{
    return stage4s_data.bobbers[checked("stage4s_bobber_wait", n, ENTRIES(stage4s_data.bobbers))].wait;
}

Stage4sSpeed stage4s_thrown_speed(unsigned n)
{
    return stage4s_data.thrown_speeds[checked("stage4s_thrown_speed", n, ENTRIES(stage4s_data.thrown_speeds))];
}

FrameList stage4s_thrown_list(void)
{
    return stage4s_data.thrown_list;
}

/* ---- the boss ---- */

FrameList stage4s_boss_list(unsigned index)
{
    return stage4s_data.boss_lists[checked("stage4s_boss_list", index, ENTRIES(stage4s_data.boss_lists))];
}

bool stage4s_boss_faces_player(uint8_t state)
{
    return stage4s_data.boss_faces_player[checked("stage4s_boss_faces_player", state, ENTRIES(stage4s_data.boss_faces_player))] != 0;
}

bool stage4s_boss_stunnable(uint8_t state)
{
    return stage4s_data.boss_stunnable[checked("stage4s_boss_stunnable", state, ENTRIES(stage4s_data.boss_stunnable))] != 0;
}

/* Helpers 0 to 4: slots $11 to $15 less $11 (object/stage4s_boss.c). */
uint8_t stage4s_boss_helper_kind(unsigned n)
{
    return stage4s_data.boss_helper_kinds[data_index(n, STAGE4S_HELPERS, __func__)];
}

int16_t stage4s_boss_walk_vx(unsigned direction)
{
    return stage4s_data.boss_walk_vxs[checked("stage4s_boss_walk_vx", direction, ENTRIES(stage4s_data.boss_walk_vxs))];
}

/* The original masks here: object/calls_b44.c:553 (the move count is masked to its low two bits). */
uint8_t stage4s_boss_move_wait(unsigned count)
{
    return stage4s_data.boss_move_waits[count & 0x03u];
}

uint8_t stage4s_boss_move_pick(uint8_t row_and_random)
{
    return stage4s_data.boss_move_picks[checked("stage4s_boss_move_pick", row_and_random, ENTRIES(stage4s_data.boss_move_picks))];
}

uint8_t stage4s_boss_move_state(unsigned pick)
{
    return stage4s_data.boss_move_states[checked("stage4s_boss_move_state", pick, ENTRIES(stage4s_data.boss_move_states))];
}

Stage4sSpeed stage4s_boss_flight(unsigned pick)
{
    return stage4s_data.boss_flights[data_index(pick, 8u, __func__)];
}

uint8_t stage4s_boss_bounce_pick(unsigned random)
{
    return stage4s_data.boss_bounce_picks[data_index(random, 16u, __func__)];
}

int16_t stage4s_boss_return_vx(unsigned left_half)
{
    return stage4s_data.boss_return_vxs[data_index(left_half, 2u, __func__)];
}

uint16_t stage4s_boss_swoop_speed(unsigned pick)
{
    return stage4s_data.boss_swoop_speeds[data_index(pick, 4u, __func__)];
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

/* The address word at the entry (its number) of table 0 or 1 (the second starts eight words on, $BD1B), and the word `word`
   on from its address (a row's low nibble plus sixteen a quarter): the loops of object/stage4s_boss.c erase. The words lie from
   $BD0B to $BD2F, where code begins (tools/tablegen gen_stage4s.c). */
TileWord stage4s_boss_erase_word(unsigned table, unsigned entry, unsigned word, bool *present_out)
{
    const Stage4sErase *e = &stage4s_data.boss_erase[checked("stage4s_boss_erase_word (entry)", (table ? STAGE4S_ERASE_SECOND : 0u) + entry, STAGE4S_ERASE_ENTRIES)]
                             [checked("stage4s_boss_erase_word (word)", word, STAGE4S_ERASE_WORDS)];

    *present_out = e->present != 0;
    return e->at;
}
