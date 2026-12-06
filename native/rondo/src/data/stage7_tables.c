/*
 * stage7_tables.c: the readers of zStage 7's objects' tables (stage7_tables.h), over the tables as the game holds them
 * (stage7_data.h, written by tools/tablegen). Each reader indexes as the original's code did: an index in a byte where it took
 * one, so a reader gives what the original read for every index the game can pass.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/stage7_data.h"
#include "data/stage7_tables.h"

#define CRAWLER_FIRST_BOX_FRAME 0x2Au
#define COLUMN_FIRST_BOX_FRAME 0x5Cu
#define BOXED_FIRST_FRAME 0x6Eu

/* A list a pick reaches that the tables have none for: a pick no table of the game gives (tools/tablegen gen_stage7.c names the
   picks each list is written for). */
static FrameList present(FrameList list, const char *what, unsigned index)
{
    if (!list) {
        fprintf(stderr, "rondo: stage 7 has no %s list %u\n", what, index);
        exit(1);
    }
    return list;
}

uint8_t stage7_sink_full_height(unsigned arg)
{
    return stage7_data.sink_full_heights[arg & 0xFFu];
}

uint8_t stage7_sink_width(unsigned arg)
{
    return stage7_data.sink_widths[arg & 0xFFu];
}

uint8_t stage7_sink_first_drop(unsigned frame)
{
    return stage7_data.sink_first_drops[frame & 7u];
}

int16_t stage7_shove_speed(unsigned side)
{
    return stage7_data.shove_speeds[side & 1u];
}

uint8_t stage7_swing_frame_step(unsigned phase)
{
    return stage7_data.swing_frame_steps[phase & 0xFFu];
}

/* Two bytes a phase at twice the phase, in a byte: the angle's step, then the scale. */
uint8_t stage7_swing_angle_step(unsigned phase)
{
    return stage7_data.swing_phases[phase & 0x7Fu].first;
}

uint8_t stage7_swing_scale(unsigned phase)
{
    return stage7_data.swing_phases[phase & 0x7Fu].second;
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

/* The row of the box table a frame picks: (frame less $2A) doubled, in a byte, as the original indexed it. */
uint8_t stage7_crawler_half_width(uint8_t frame)
{
    return stage7_data.crawler_boxes[(uint8_t)(frame - CRAWLER_FIRST_BOX_FRAME) & 0x7Fu].first;
}

uint8_t stage7_crawler_half_height(uint8_t frame)
{
    return stage7_data.crawler_boxes[(uint8_t)(frame - CRAWLER_FIRST_BOX_FRAME) & 0x7Fu].second;
}

/* Eight bytes a piece at eight times the piece, in a byte. */
Stage7PieceStart stage7_crawler_piece(unsigned piece)
{
    return stage7_data.crawler_pieces[piece & 0x1Fu];
}

FrameList stage7_thrower_list(Stage7ThrowerList list)
{
    return stage7_data.thrower_lists[list];
}

int16_t stage7_thrower_step_speed(unsigned way)
{
    return stage7_data.thrower_step_speeds[way & 0xFFu];
}

uint8_t stage7_thrower_rest(unsigned turn)
{
    return stage7_data.thrower_rests[turn & 3u];
}

int16_t stage7_thrower_leap_speed(unsigned way)
{
    return stage7_data.thrower_leap_speeds[way & 0xFFu];
}

Stage7Burst stage7_thrower_piece(unsigned piece)
{
    return stage7_data.thrower_pieces[piece & 0x1Fu];
}

int16_t stage7_hopper_wobble(unsigned step)
{
    return stage7_data.hopper_wobbles[step & 7u];
}

/* A word for each 32 pixels of distance, at twice the steps in a byte. */
int16_t stage7_hopper_leap_speed(unsigned distance)
{
    return stage7_data.hopper_leap_speeds[(distance >> 5) & 0x7Fu];
}

FrameList stage7_hopper_list(void)
{
    return stage7_data.hopper_list;
}

uint8_t stage7_column_hitbox_dx(uint8_t frame)
{
    return stage7_data.column_hitbox_dx[(uint8_t)(frame - COLUMN_FIRST_BOX_FRAME)];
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
    return stage7_data.column_throw_repeats[index & 0xFFu];
}

uint8_t stage7_column_throw_way(unsigned round)
{
    return stage7_data.column_throw_ways[round & 1u];
}

uint8_t stage7_column_thrown_kind(unsigned pick)
{
    return stage7_data.column_thrown_kinds[pick & 0xFFu];
}

/* The list the word at twice the pick plus the way, in a byte, names. */
FrameList stage7_column_throw_list(unsigned pick, unsigned way)
{
    unsigned at = (uint8_t)((pick << 1) + way);

    return present(stage7_data.column_throw_lists[at], "throw", at);
}

FrameList stage7_column_leave_list(unsigned round)
{
    return stage7_data.column_leave_lists[round & 1u];
}

/* Four bytes a record at eight times the pick plus four times the facing, in a byte. */
Stage7Launch stage7_launch_speeds(unsigned pick, unsigned facing_left)
{
    return stage7_data.launch_speeds[(uint8_t)((pick << 3) + (facing_left << 2)) >> 2];
}

FrameList stage7_flight_list(unsigned pick)
{
    return present(stage7_data.flight_lists[pick & 0x7Fu], "flight", pick & 0x7Fu);
}

int16_t stage7_boxed_step(unsigned facing_left)
{
    return stage7_data.boxed_steps[facing_left & 0xFFu];
}

FrameList stage7_boxed_list(void)
{
    return stage7_data.boxed_list;
}

/* Four bytes a frame at four times (frame less $6E), in a byte. */
Stage7Box stage7_boxed_box(uint8_t frame)
{
    return stage7_data.boxed_boxes[(uint8_t)(frame - BOXED_FIRST_FRAME) & 0x3Fu];
}

FrameList stage7_trail_list(unsigned pick)
{
    return present(stage7_data.trail_lists[pick & 0x7Fu], "trail", pick & 0x7Fu);
}

bool stage7_knight_faces_player(unsigned state)
{
    return stage7_data.knight_faces_player[state & 0xFFu] != 0;
}

FrameList stage7_knight_list(Stage7KnightList list)
{
    return stage7_data.knight_lists[list];
}

int16_t stage7_knight_step_speed(unsigned way)
{
    return stage7_data.knight_step_speeds[way & 0xFFu];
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
    return stage7_data.knight_slide_speeds[facing_left & 0x7Fu];
}

int16_t stage7_knight_slide_slowing(unsigned facing_left)
{
    return stage7_data.knight_slide_slowing[facing_left & 0x7Fu];
}

Stage7Launch stage7_knight_jump(unsigned distance)
{
    return stage7_data.knight_jumps[(distance >> 5) & 0x3Fu];
}

int16_t stage7_knight_hop_speed(unsigned distance)
{
    return stage7_data.knight_hops[(distance >> 5) & 0x7Fu];
}

uint8_t stage7_knight_air_frame(unsigned rising)
{
    return stage7_data.knight_air_frames[rising & 1u];
}

/* Rows 0 to 2: the knight's three weapon frames (object/stage7_knight.c). */
Stage7Box stage7_knight_weapon_box(unsigned row)
{
    return stage7_data.knight_weapon_boxes[row % STAGE7_WEAPON_BOXES];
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
    return stage7_data.tile_swap_frames[arg & 0xFFu];
}

FrameList stage7_wall_list(Stage7WallList list)
{
    return stage7_data.wall_lists[list];
}

uint8_t stage7_guard_piece_count(unsigned index)
{
    return stage7_data.guard_piece_counts[index % STAGE7_PIECE_COUNTS];
}

uint8_t stage7_orbit_start_angle(unsigned arg)
{
    return stage7_data.orbit_start_angles[arg & 0xFFu];
}

/* A word for each start argument at twice it, in a byte. */
uint16_t stage7_spawn_wait(unsigned arg)
{
    return stage7_data.spawn_waits[arg & 0x7Fu];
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
    return stage7_data.guard_offsets[guard % STAGE7_GUARDS].x;
}

int16_t stage7_guard_offset_y(unsigned guard)
{
    return stage7_data.guard_offsets[guard % STAGE7_GUARDS].y;
}

uint8_t stage7_piece_count(unsigned index)
{
    return stage7_data.piece_counts[index % STAGE7_PIECE_COUNTS];
}

int16_t stage7_piece_speed_x(unsigned index)
{
    return stage7_data.piece_speeds[index % STAGE7_PIECE_COUNTS].x;
}

int16_t stage7_piece_speed_y(unsigned index)
{
    return stage7_data.piece_speeds[index % STAGE7_PIECE_COUNTS].y;
}
