/*
 * stage7_tables.c: the readers of zStage 7's objects' tables (stage7_tables.h), over the tables as the game holds them
 * (stage7_data.h, written by tools/tablegen). A table that held a count of its own is read by an index checked against that
 * count: an index past it stops the run with a message naming the reader, the index and the count. A table whose index the
 * original masked to its size (a count of two, four or eight) keeps the mask.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/stage7_data.h"
#include "data/stage7_tables.h"
#include "data/data_internal.h"

#define CRAWLER_FIRST_BOX_FRAME 0x2Au
#define COLUMN_FIRST_BOX_FRAME 0x5Cu
#define BOXED_FIRST_FRAME 0x6Eu

/* An index past a table's own entries: the original has no entry there. Say which reader, the index and the entry count, and stop. */
static unsigned within(const char *reader, unsigned index, unsigned count)
{
    if (index >= count) {
        fprintf(stderr, "rondo: %s: index %u is past the table's %u entries\n", reader, index, count);
        exit(1);
    }
    return index;
}

#define COUNT(a) ((unsigned)(sizeof(a) / sizeof((a)[0])))
#define AT(reader, array, index) (stage7_data.array[within(reader, (index), COUNT(stage7_data.array))])

uint8_t stage7_sink_full_height(unsigned arg)
{
    return AT("stage7_sink_full_height", sink_full_heights, arg);
}

uint8_t stage7_sink_width(unsigned arg)
{
    return AT("stage7_sink_width", sink_widths, arg);
}

uint8_t stage7_sink_first_drop(unsigned frame)
{
    return stage7_data.sink_first_drops[data_index(frame, 8u, __func__)];
}

int16_t stage7_shove_speed(unsigned side)
{
    return stage7_data.shove_speeds[side & 1u];
}

uint8_t stage7_swing_frame_step(unsigned phase)
{
    return AT("stage7_swing_frame_step", swing_frame_steps, phase);
}

/* Two bytes a phase: the angle's step, then the scale. The disc has one whole phase before the code. */
uint8_t stage7_swing_angle_step(unsigned phase)
{
    return AT("stage7_swing_angle_step", swing_phases, phase).first;
}

uint8_t stage7_swing_scale(unsigned phase)
{
    return AT("stage7_swing_scale", swing_phases, phase).second;
}

FrameList stage7_list(Stage7List list)
{
    return stage7_data.lists[list];
}

uint16_t stage7_thrower_wait(unsigned pick)
{
    return stage7_data.thrower_waits[pick & 3u];
}

int16_t stage7_crawler_lunge(unsigned pick)
{
    return stage7_data.crawler_lunges[pick & 7u];
}

int16_t stage7_crawler_walk_speed(unsigned pick)
{
    return stage7_data.crawler_walk_speeds[pick & 3u];
}

/* The row of the box table a frame picks: the frame less $2A, frames $2A to $36. */
uint8_t stage7_crawler_half_width(uint8_t frame)
{
    return AT("stage7_crawler_half_width", crawler_boxes, (uint8_t)(frame - CRAWLER_FIRST_BOX_FRAME)).first;
}

uint8_t stage7_crawler_half_height(uint8_t frame)
{
    return AT("stage7_crawler_half_height", crawler_boxes, (uint8_t)(frame - CRAWLER_FIRST_BOX_FRAME)).second;
}

/* Eight bytes a piece: the eight pieces. */
Stage7PieceStart stage7_crawler_piece(unsigned piece)
{
    return AT("stage7_crawler_piece", crawler_pieces, piece);
}

FrameList stage7_thrower_list(Stage7ThrowerList list)
{
    return stage7_data.thrower_lists[list];
}

int16_t stage7_thrower_step_speed(unsigned way)
{
    return AT("stage7_thrower_step_speed", thrower_step_speeds, way);
}

uint8_t stage7_thrower_rest(unsigned turn)
{
    return stage7_data.thrower_rests[turn & 3u];
}

int16_t stage7_thrower_leap_speed(unsigned way)
{
    return AT("stage7_thrower_leap_speed", thrower_leap_speeds, way);
}

Stage7Burst stage7_thrower_piece(unsigned piece)
{
    return AT("stage7_thrower_piece", thrower_pieces, piece);
}

int16_t stage7_hopper_wobble(unsigned step)
{
    return stage7_data.hopper_wobbles[step & 7u];
}

/* A word for each 32 pixels of distance. */
int16_t stage7_hopper_leap_speed(unsigned distance)
{
    return AT("stage7_hopper_leap_speed", hopper_leap_speeds, distance >> 5);
}

FrameList stage7_hopper_list(void)
{
    return stage7_data.hopper_list;
}

/* Frames $5C to $61. Frame 0, a slot's first tick before its record is loaded, is the one frame below them the original reads (a
   byte past the table its next instructions overwrite): it has its own entry. */
uint8_t stage7_column_hitbox_dx(uint8_t frame)
{
    if (frame == 0)
        return stage7_data.column_hitbox_dx_before_first;
    return AT("stage7_column_hitbox_dx", column_hitbox_dx, (uint8_t)(frame - COLUMN_FIRST_BOX_FRAME));
}

int16_t stage7_column_side_step(unsigned arg)
{
    return stage7_data.column_side_steps[arg & 1u];
}

uint16_t stage7_column_wait(unsigned pick)
{
    return stage7_data.column_waits[pick & 3u];
}

uint16_t stage7_column_steps(unsigned pick)
{
    return stage7_data.column_steps[pick & 3u];
}

FrameList stage7_column_stand_list(unsigned round)
{
    return stage7_data.column_stand_lists[round & 1u];
}

uint8_t stage7_column_throw_pick(unsigned pick)
{
    return stage7_data.column_throw_picks[pick & 0x0Fu];
}

uint8_t stage7_column_throw_repeats(unsigned index)
{
    return AT("stage7_column_throw_repeats", column_throw_repeats, index);
}

uint8_t stage7_column_throw_way(unsigned round)
{
    return stage7_data.column_throw_ways[round & 1u];
}

uint8_t stage7_column_thrown_kind(unsigned pick)
{
    return AT("stage7_column_thrown_kind", column_thrown_kinds, pick);
}

/* The list the entry the pick plus the way names (the table has six). */
FrameList stage7_column_throw_list(unsigned pick, unsigned way)
{
    return AT("stage7_column_throw_list", column_throw_lists, pick + way);
}

FrameList stage7_column_leave_list(unsigned round)
{
    return stage7_data.column_leave_lists[round & 1u];
}

/* Four bytes a record, a record for each pick and facing. */
Stage7Launch stage7_launch_speeds(unsigned pick, unsigned facing_left)
{
    return AT("stage7_launch_speeds", launch_speeds, (pick << 1) + facing_left);
}

FrameList stage7_flight_list(unsigned pick)
{
    return AT("stage7_flight_list", flight_lists, pick);
}

int16_t stage7_boxed_step(unsigned facing_left)
{
    return AT("stage7_boxed_step", boxed_steps, facing_left);
}

FrameList stage7_boxed_list(void)
{
    return stage7_data.boxed_list;
}

/* Four bytes a frame: frames $6E to $74. */
Stage7Box stage7_boxed_box(uint8_t frame)
{
    return AT("stage7_boxed_box", boxed_boxes, (uint8_t)(frame - BOXED_FIRST_FRAME));
}

FrameList stage7_trail_list(unsigned pick)
{
    return AT("stage7_trail_list", trail_lists, pick);
}

bool stage7_knight_faces_player(unsigned state)
{
    return AT("stage7_knight_faces_player", knight_faces_player, state) != 0;
}

FrameList stage7_knight_list(Stage7KnightList list)
{
    return stage7_data.knight_lists[list];
}

int16_t stage7_knight_step_speed(unsigned way)
{
    return AT("stage7_knight_step_speed", knight_step_speeds, way);
}

uint8_t stage7_knight_phase_substate(unsigned phase)
{
    return stage7_data.knight_phase_substates[phase & 3u];
}

uint8_t stage7_knight_phase_count(unsigned phase)
{
    return stage7_data.knight_phase_counts[phase & 3u];
}

int16_t stage7_knight_slide_speed(unsigned facing_left)
{
    return AT("stage7_knight_slide_speed", knight_slide_speeds, facing_left);
}

int16_t stage7_knight_slide_slowing(unsigned facing_left)
{
    return AT("stage7_knight_slide_slowing", knight_slide_slowing, facing_left);
}

Stage7Launch stage7_knight_jump(unsigned distance)
{
    return AT("stage7_knight_jump", knight_jumps, distance >> 5);
}

int16_t stage7_knight_hop_speed(unsigned distance)
{
    return AT("stage7_knight_hop_speed", knight_hops, distance >> 5);
}

uint8_t stage7_knight_air_frame(unsigned rising)
{
    return stage7_data.knight_air_frames[rising & 1u];
}

/* Rows 0 to 2: the knight's three weapon frames (object/stage7_knight.c). */
Stage7Box stage7_knight_weapon_box(unsigned row)
{
    return stage7_data.knight_weapon_boxes[data_index(row, STAGE7_WEAPON_BOXES, __func__)];
}

TileWord stage7_tile_anim_destination(unsigned row)
{
    return stage7_data.tile_anim_destinations[row & 7u];
}

TileWord stage7_tile_anim_source(unsigned run, unsigned row)
{
    return stage7_data.tile_anim_sources[run & 7u][row & 7u];
}

uint8_t stage7_tile_swap_frame(unsigned arg)
{
    return AT("stage7_tile_swap_frame", tile_swap_frames, arg);
}

FrameList stage7_wall_list(Stage7WallList list)
{
    return stage7_data.wall_lists[list];
}

uint8_t stage7_guard_piece_count(unsigned index)
{
    return stage7_data.guard_piece_counts[data_index(index, STAGE7_PIECE_COUNTS, __func__)];
}

uint8_t stage7_orbit_start_angle(unsigned arg)
{
    return AT("stage7_orbit_start_angle", orbit_start_angles, arg);
}

/* A word for each start argument: the disc has two before the code. */
uint16_t stage7_spawn_wait(unsigned arg)
{
    return AT("stage7_spawn_wait", spawn_waits, arg);
}

bool stage7_guard_start(unsigned index, Stage7Start *out)
{
    if (index >= stage7_data.guard_start_count)
        return false;
    *out = stage7_data.guard_starts[index];
    return true;
}

/* Guards 0 to 2: the three slots before the opening object (object/stage7_opener.c). */
int16_t stage7_guard_offset_x(unsigned guard)
{
    return stage7_data.guard_offsets[data_index(guard, STAGE7_GUARDS, __func__)].x;
}

int16_t stage7_guard_offset_y(unsigned guard)
{
    return stage7_data.guard_offsets[data_index(guard, STAGE7_GUARDS, __func__)].y;
}

uint8_t stage7_piece_count(unsigned index)
{
    return stage7_data.piece_counts[data_index(index, STAGE7_PIECE_COUNTS, __func__)];
}

int16_t stage7_piece_speed_x(unsigned index)
{
    return stage7_data.piece_speeds[data_index(index, STAGE7_PIECE_COUNTS, __func__)].x;
}

int16_t stage7_piece_speed_y(unsigned index)
{
    return stage7_data.piece_speeds[data_index(index, STAGE7_PIECE_COUNTS, __func__)].y;
}
