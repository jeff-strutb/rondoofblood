/*
 * stage7_data.h: zStage 7's objects' tables as the game holds them: the schema of gen/stage7_data.c, which tools/tablegen writes
 * from the disc. data/stage7_tables.c reads them for the rest of the game (stage7_tables.h says what each is). An array's length
 * is the table's own: the entries the disc has between its start and where the next table or the code begins. A reader checks
 * its index against that length and stops the run with a message past it.
 */
#ifndef RONDO_STAGE7_DATA_H
#define RONDO_STAGE7_DATA_H

#include <stdint.h>

#include "data/frame_list.h"
#include "data/stage7_tables.h"

#define STAGE7_LISTS 8
#define STAGE7_THROWER_LISTS 4
#define STAGE7_KNIGHT_LISTS 6
#define STAGE7_WALL_LISTS 6
#define STAGE7_GUARDS 3
#define STAGE7_WEAPON_BOXES 3
#define STAGE7_TILE_ANIM_ROWS 8
#define STAGE7_TILE_ANIM_RUNS 8

typedef struct Stage7Pair {
    uint8_t first, second;
} Stage7Pair;
typedef struct Stage7Offset {
    int16_t x, y;                       /* speeds, 8.8 */
} Stage7Offset;

typedef struct Stage7Data {
    uint8_t sink_full_heights[4];
    uint8_t sink_widths[4];
    uint8_t sink_first_drops[8];
    int16_t shove_speeds[2];
    uint8_t swing_frame_steps[4];
    Stage7Pair swing_phases[1];                 /* the angle's step, then the scale: one whole pair before the code */
    FrameList lists[STAGE7_LISTS];              /* by Stage7List */
    uint16_t thrower_waits[4];
    int16_t crawler_lunges[8];
    int16_t crawler_walk_speeds[4];
    Stage7Pair crawler_boxes[13];               /* half width, half height, by frame less $2A: frames $2A to $36 */
    Stage7PieceStart crawler_pieces[8];
    FrameList thrower_lists[STAGE7_THROWER_LISTS];
    int16_t thrower_step_speeds[2];
    uint8_t thrower_rests[4];
    int16_t thrower_leap_speeds[2];
    Stage7Burst thrower_pieces[STAGE7_THROWER_PIECES];
    int16_t hopper_wobbles[8];
    int16_t hopper_leap_speeds[8];              /* by the distance in steps of 32 pixels */
    FrameList hopper_list;
    uint8_t column_hitbox_dx[6];                /* by frame less $5C: frames $5C to $61 */
    uint8_t column_hitbox_dx_before_first;      /* what the original reads for frame 0 (a slot's first tick): see NOTES Reads past the table */
    int16_t column_side_steps[2];
    uint16_t column_waits[4];
    uint16_t column_steps[4];
    FrameList column_stand_lists[2];
    uint8_t column_throw_picks[16];
    uint8_t column_throw_repeats[12];            /* four for each pick, picks 0 to 2 */
    uint8_t column_throw_ways[2];               /* the entry its throw adds to the pick: 0, or 3 turned the other way */
    uint8_t column_thrown_kinds[3];
    FrameList column_throw_lists[6];            /* the pick plus the way: entries 0 to 5 */
    FrameList column_leave_lists[2];
    Stage7Launch launch_speeds[4];              /* by twice the pick plus the facing */
    FrameList flight_lists[2];                  /* by pick */
    int16_t boxed_steps[2];
    FrameList boxed_list;
    Stage7Box boxed_boxes[7];                   /* by frame less $6E: frames $6E to $74 */
    FrameList trail_lists[2];                   /* by pick */
    uint8_t knight_faces_player[8];
    FrameList knight_lists[STAGE7_KNIGHT_LISTS];
    int16_t knight_step_speeds[2];
    uint8_t knight_phase_substates[4];
    uint8_t knight_phase_counts[4];
    int16_t knight_slide_speeds[2];
    int16_t knight_slide_slowing[2];
    Stage7Launch knight_jumps[8];               /* by the distance in steps of 32 pixels */
    int16_t knight_hops[8];
    uint8_t knight_air_frames[2];
    Stage7Box knight_weapon_boxes[STAGE7_WEAPON_BOXES];
    TileWord tile_anim_destinations[STAGE7_TILE_ANIM_ROWS];
    TileWord tile_anim_sources[STAGE7_TILE_ANIM_RUNS][STAGE7_TILE_ANIM_ROWS];
    uint8_t tile_swap_frames[12];
    FrameList wall_lists[STAGE7_WALL_LISTS];
    uint8_t guard_piece_counts[STAGE7_PIECE_COUNTS];
    uint8_t orbit_start_angles[3];
    uint16_t spawn_waits[2];
    const Stage7Start *guard_starts;
    uint8_t guard_start_count;
    Stage7Offset guard_offsets[STAGE7_GUARDS];
    uint8_t piece_counts[STAGE7_PIECE_COUNTS];
    Stage7Offset piece_speeds[STAGE7_PIECE_COUNTS];
} Stage7Data;

extern const Stage7Data stage7_data;

#endif
