/*
 * stage4_a_tables.c: the readers of stage 4's first slice's tables (stage4_a_tables.h), over the tables as the game holds them
 * (stage4_a_data.h, written by tools/tablegen). Each indexes as the original's code did: in a byte where it took one, so a reader
 * gives what the original read for every index the game can pass.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/stage4_a_data.h"
#include "data/stage4_a_tables.h"

/* A list a number reaches that the tables have none for: a number no table of the game gives (tools/tablegen gen_stage4.c names
   the numbers each list is written for). */
static FrameList present(FrameList list, const char *what, unsigned index)
{
    if (!list) {
        fprintf(stderr, "rondo: stage 4 has no %s list %u\n", what, index);
        exit(1);
    }
    return list;
}

/* Words by the count's low three bits, doubled in a byte. */
uint16_t stage4_a_shatter_level(unsigned count)
{
    return stage4_a_data.shatter_levels[count & 7u];
}

uint16_t stage4_a_drop_level(unsigned count)
{
    return stage4_a_data.drop_levels[count & 7u];
}

/* Eight bytes a shard, for the $18 the throw's loop counts. */
Stage4Shard stage4_a_shard(unsigned shard)
{
    return stage4_a_data.shards[shard % STAGE4_SHARDS];
}

/* A word table at twice the number, in a byte. */
FrameList stage4_a_fall_list(unsigned number)
{
    return present(stage4_a_data.fall_lists[number & 0x7Fu], "falling", number & 0x7Fu);
}

FrameList stage4_a_arg_list(unsigned arg)
{
    return present(stage4_a_data.arg_lists[arg & 0x7Fu], "argument", arg & 0x7Fu);
}

/* Two bytes an argument at twice the argument, in a byte. */
Stage4LanternPlace stage4_a_lantern_place(unsigned arg)
{
    return stage4_a_data.lantern_places[arg & 0x7Fu];
}

/* Eight bytes a number at eight times the argument, in a byte. */
Stage4Lantern stage4_a_lantern(unsigned number)
{
    return stage4_a_data.lanterns[number & 0x1Fu];
}

uint8_t stage4_a_shard_frame(unsigned arg)
{
    return stage4_a_data.shard_frames[arg & 0xFFu];
}

/* Four bytes an argument at four times the argument, in a byte. */
Stage4Velocity stage4_a_shard_speed(unsigned arg)
{
    return stage4_a_data.shard_speeds[arg & 0x3Fu];
}

int16_t stage4_a_orbit_kick(unsigned side)
{
    return stage4_a_data.orbit_kicks[side & 1u];
}

int16_t stage4_a_link_drop(unsigned link)
{
    return stage4_a_data.link_drops[link % STAGE4_LINKS];
}

uint8_t stage4_a_link_delay(unsigned link)
{
    return stage4_a_data.link_delays[link % STAGE4_LINKS];
}

FrameList stage4_a_bob_list(void)
{
    return stage4_a_data.bob_list;
}

FrameList stage4_a_wait_player_list(void)
{
    return stage4_a_data.wait_player_list;
}

FrameList stage4_a_fade_list(void)
{
    return stage4_a_data.fade_list;
}

Stage4SixPiece stage4_a_six_piece(unsigned piece)
{
    return stage4_a_data.six_pieces[piece % STAGE4_SIX_PIECES];
}

/* The number is the byte offset into the word table: the list is at half of it. */
FrameList stage4_a_facing_list(unsigned number)
{
    unsigned index = number >> 1;

    if (index >= STAGE4_FACING_LISTS)
        return present(NULL, "facing", index);
    return present(stage4_a_data.facing_lists[index], "facing", index);
}

FrameList stage4_a_always_list(unsigned number)
{
    unsigned index = number >> 1;

    if (index >= STAGE4_ALWAYS_LISTS)
        return present(NULL, "always-facing", index);
    return stage4_a_data.always_lists[index];
}

int16_t stage4_a_charge_x(unsigned facing_left)
{
    return stage4_a_data.charge_x[facing_left & 1u];
}

/* A word at twice the argument's bits 1 to 7 over two, in a byte: the caller has bit 7 clear. */
int16_t stage4_a_charge_y(unsigned arg)
{
    return stage4_a_data.charge_y[(arg >> 1) & 0x3Fu];
}

/* Four bytes a row at four times the row, in a byte; the row is a nibble. */
Stage4Velocity stage4_a_pick_speed(unsigned row)
{
    return stage4_a_data.pick_speeds[row & 0x0Fu];
}

uint8_t stage4_a_state_by_distance(unsigned nibble)
{
    return stage4_a_data.state_by_distance[nibble & 0x0Fu];
}

int16_t stage4_a_pull(unsigned side)
{
    return stage4_a_data.pulls[side & 1u];
}

int16_t stage4_a_walk_speed(unsigned side)
{
    return stage4_a_data.walk_speeds[side & 1u];
}

uint8_t stage4_a_walk_timer(unsigned pick)
{
    return stage4_a_data.walk_timers[pick & 7u];
}

int16_t stage4_a_walk_x(unsigned way)
{
    return stage4_a_data.walk_x[way & 1u];
}

uint8_t stage4_a_fire_timer(unsigned shots)
{
    return stage4_a_data.fire_timers[shots & 3u];
}

int16_t stage4_a_hop_speed(unsigned way)
{
    return stage4_a_data.hop_speeds[way & 1u];
}

/* Eight bytes a piece at eight times the piece, for the six the loop counts. */
Stage4Burst stage4_a_burst(unsigned piece)
{
    return stage4_a_data.bursts[piece % STAGE4_SIX_PIECES];
}
