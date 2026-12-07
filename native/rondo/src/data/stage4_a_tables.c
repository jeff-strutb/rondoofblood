/*
 * stage4_a_tables.c: the readers of stage 4's first slice's tables (stage4_a_tables.h), over the tables as the game holds them
 * (stage4_a_data.h, written by tools/tablegen). Each indexes as the original's code did: in a byte where it took one, so a reader
 * gives what the original read for every index the game can pass.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/stage4_a_data.h"
#include "data/stage4_a_tables.h"
#include "data/data_internal.h"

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

#define ENTRIES(table) (sizeof(table) / sizeof((table)[0]))

/* An index past the table's entries: the tables hold the original's own entries (tools/tablegen gen_stage4.c says where each ends
   and what the stream gives), so a bigger index is a fault of the caller. */
static unsigned checked(const char *reader, unsigned index, unsigned entries)
{
    if (index >= entries) {
        fprintf(stderr, "rondo: %s: index %u is past the table's %u entries\n", reader, index, entries);
        exit(1);
    }
    return index;
}

/* Words by the count's low three bits, doubled in a byte. The original masks
 * the count inside the reading helper, `(count & 0x07) << 1`
 * (object/stage04_objects_a.c:56, water_level), for both the shatter table
 * (:203, FlickerThenShatter07DA) and the drop table (FlickerThenDrop07DA); the
 * caller passes the whole down-counter, which runs to 0x80. */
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
    return stage4_a_data.shards[data_index(shard, STAGE4_SHARDS, __func__)];
}

/* A word table at twice the number: six words. */
FrameList stage4_a_fall_list(unsigned number)
{
    return stage4_a_data.fall_lists[checked("stage4_a_fall_list", number, ENTRIES(stage4_a_data.fall_lists))];
}

FrameList stage4_a_arg_list(unsigned arg)
{
    return stage4_a_data.arg_lists[checked("stage4_a_arg_list", arg, ENTRIES(stage4_a_data.arg_lists))];
}

/* Two bytes an argument at twice the argument: four places. */
Stage4LanternPlace stage4_a_lantern_place(unsigned arg)
{
    return stage4_a_data.lantern_places[checked("stage4_a_lantern_place", arg, ENTRIES(stage4_a_data.lantern_places))];
}

/* Eight bytes a number at eight times the argument: four lanterns. */
Stage4Lantern stage4_a_lantern(unsigned number)
{
    return stage4_a_data.lanterns[checked("stage4_a_lantern", number, ENTRIES(stage4_a_data.lanterns))];
}

uint8_t stage4_a_shard_frame(unsigned arg)
{
    return stage4_a_data.shard_frames[checked("stage4_a_shard_frame", arg, ENTRIES(stage4_a_data.shard_frames))];
}

/* Four bytes an argument at four times the argument: four rows. */
Stage4Velocity stage4_a_shard_speed(unsigned arg)
{
    return stage4_a_data.shard_speeds[checked("stage4_a_shard_speed", arg, ENTRIES(stage4_a_data.shard_speeds))];
}

int16_t stage4_a_orbit_kick(unsigned side)
{
    return stage4_a_data.orbit_kicks[side & 1u];
}

int16_t stage4_a_link_drop(unsigned link)
{
    return stage4_a_data.link_drops[data_index(link, STAGE4_LINKS, __func__)];
}

uint8_t stage4_a_link_delay(unsigned link)
{
    return stage4_a_data.link_delays[data_index(link, STAGE4_LINKS, __func__)];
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
    return stage4_a_data.six_pieces[data_index(piece, STAGE4_SIX_PIECES, __func__)];
}

/* The number is the entry of the word table. */
FrameList stage4_a_facing_list(unsigned number)
{
    unsigned index = number;

    if (index >= STAGE4_FACING_LISTS)
        return present(NULL, "facing", index);
    return present(stage4_a_data.facing_lists[index], "facing", index);
}

/* The number is the entry of the word table. */
FrameList stage4_a_always_list(unsigned number)
{
    unsigned index = number;

    if (index >= STAGE4_ALWAYS_LISTS)
        return present(NULL, "always-facing", index);
    return stage4_a_data.always_lists[index];
}

int16_t stage4_a_charge_x(unsigned facing_left)
{
    return stage4_a_data.charge_x[data_index(facing_left, 2u, __func__)];
}

/* A word at twice the argument's bits 1 to 7 over two: the caller has bit 7 clear, and the chargers' arguments are 0 and 2. */
int16_t stage4_a_charge_y(unsigned arg)
{
    return stage4_a_data.charge_y[checked("stage4_a_charge_y", arg >> 1, ENTRIES(stage4_a_data.charge_y))];
}

/* Four bytes a row at four times the row, in a byte; the row is a nibble. */
Stage4Velocity stage4_a_pick_speed(unsigned row)
{
    return stage4_a_data.pick_speeds[data_index(row, 16u, __func__)];
}

uint8_t stage4_a_state_by_distance(unsigned nibble)
{
    return stage4_a_data.state_by_distance[data_index(nibble, 16u, __func__)];
}

int16_t stage4_a_pull(unsigned side)
{
    return stage4_a_data.pulls[side & 1u];
}

int16_t stage4_a_walk_speed(unsigned side)
{
    return stage4_a_data.walk_speeds[data_index(side, 2u, __func__)];
}

uint8_t stage4_a_walk_timer(unsigned pick)
{
    return stage4_a_data.walk_timers[data_index(pick, 8u, __func__)];
}

int16_t stage4_a_walk_x(unsigned way)
{
    return stage4_a_data.walk_x[data_index(way, 2u, __func__)];
}

uint8_t stage4_a_fire_timer(unsigned shots)
{
    return stage4_a_data.fire_timers[data_index(shots, 4u, __func__)];
}

int16_t stage4_a_hop_speed(unsigned way)
{
    return stage4_a_data.hop_speeds[data_index(way, 2u, __func__)];
}

/* Eight bytes a piece at eight times the piece, for the six the loop counts. */
Stage4Burst stage4_a_burst(unsigned piece)
{
    return stage4_a_data.bursts[data_index(piece, STAGE4_SIX_PIECES, __func__)];
}
