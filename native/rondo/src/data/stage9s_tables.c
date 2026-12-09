/*
 * stage9s_tables.c: the readers of stage 9's secret route's objects' tables (stage9s_tables.h), over the tables as the game holds
 * them (stage9s_data.h, written by tools/tablegen). Each reader checks its index against the table's own entry count; an index
 * past it is a fault (system/fault.h), and the reader reads the table's first entry.
 */
#include "data/stage9s_data.h"
#include "data/stage9s_tables.h"
#include "system/fault.h"

/* The list a reader gives for one the tables have none of: no pairs, so it ends at its first step. */
static const FrameListData no_list[1] = { { NULL, 0, NULL, 0 } };

#define COUNT(a) ((unsigned)(sizeof(a) / sizeof((a)[0])))
#define AT(reader, array, index) (stage9s_data.array[fault_index(reader, #array, (index), COUNT(stage9s_data.array))])

/* The kinds' list table (the table at $BA0A, lists 0 to 6). */
FrameList stage9s_list(unsigned index)
{
    FrameList found = AT("stage9s_list", lists, index);

    if (!found) {
        fault("stage9s_list", "kind list", index, COUNT(stage9s_data.lists));
        found = no_list;
    }
    return found;
}

Stage9sSpeed stage9s_break_speed(unsigned piece) { return AT("stage9s_break_speed", break_speeds, piece); }
uint8_t stage9s_hanging_frame(unsigned arg) { return AT("stage9s_hanging_frame", hanging_frames, arg); }
uint8_t stage9s_hanging_wait(unsigned arg) { return AT("stage9s_hanging_wait", hanging_waits, arg); }
uint8_t stage9s_drop_list(unsigned arg) { return AT("stage9s_drop_list", drop_lists, arg); }
uint8_t stage9s_drop_facing(unsigned arg) { return AT("stage9s_drop_facing", drop_facings, arg); }
int16_t stage9s_drop_step_x(unsigned arg) { return AT("stage9s_drop_step_x", drop_steps_x, arg); }
Stage9sSpeed stage9s_drop_speed(unsigned arg) { return AT("stage9s_drop_speed", drop_speeds, arg); }
int16_t stage9s_drop_spark_vx(unsigned arg) { return AT("stage9s_drop_spark_vx", drop_spark_vxs, arg); }
uint8_t stage9s_shard_frame(unsigned arg) { return AT("stage9s_shard_frame", shard_frames, arg); }
int16_t stage9s_shard_step_x(unsigned arg) { return AT("stage9s_shard_step_x", shard_steps_x, arg); }
int16_t stage9s_shard_step_y(unsigned arg) { return AT("stage9s_shard_step_y", shard_steps_y, arg); }
Stage9sSpeed stage9s_shard_speed(unsigned arg) { return AT("stage9s_shard_speed", shard_speeds, arg); }
uint8_t stage9s_piece_frame(unsigned arg) { return AT("stage9s_piece_frame", piece_frames, arg); }
Stage9sSpeed stage9s_piece_speed(unsigned arg) { return AT("stage9s_piece_speed", piece_speeds, arg); }
uint8_t stage9s_piece_floor(unsigned arg) { return AT("stage9s_piece_floor", piece_floors, arg); }
/* The pick is the caller's random number masked to 0 to 3 (stage9s_kinds.c, next_random() & 0x03): the table's four words. */
Stage9sSpeed stage9s_rising_speed(unsigned pick) { return AT("stage9s_rising_speed", rising_speeds, pick); }

FrameList stage9s_boss_list(unsigned index)
{
    FrameList found = AT("stage9s_boss_list", boss_lists, index);

    if (!found) {
        fault("stage9s_boss_list", "boss list", index, COUNT(stage9s_data.boss_lists));
        found = no_list;
    }
    return found;
}

uint8_t stage9s_boss_hittable(unsigned state) { return AT("stage9s_boss_hittable", boss_hittable, state); }
Stage9sBox stage9s_boss_box(uint8_t frame) { return AT("stage9s_boss_box", boss_boxes, frame); }
/* The list step after a new frame of the tease list: 1 to 24 (the step counts up once the pair is read, object_play_list). */
uint8_t stage9s_boss_turns_at(uint8_t step) { return AT("stage9s_boss_turns_at", boss_turns, step); }

/* The word number, 0 to 3, of the original's table of four words (the original indexes it by byte offset 0, 2, 4, 6). */
int16_t stage9s_boss_wall_dx(unsigned word)
{
    return AT("stage9s_boss_wall_dx", boss_wall_dx, word);
}

int16_t stage9s_boss_hop_vx(unsigned band) { return AT("stage9s_boss_hop_vx", boss_hop_vx, band); }
int16_t stage9s_boss_throw_slowing(unsigned facing_left) { return AT("stage9s_boss_throw_slowing", boss_throw_slowing, facing_left); }
int16_t stage9s_boss_lunge_slowing(unsigned facing_left) { return AT("stage9s_boss_lunge_slowing", boss_lunge_slowing, facing_left); }
int16_t stage9s_boss_hurt_slowing(unsigned facing_left) { return AT("stage9s_boss_hurt_slowing", boss_hurt_slowing, facing_left); }
