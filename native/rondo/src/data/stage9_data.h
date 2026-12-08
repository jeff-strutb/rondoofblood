/*
 * stage9_data.h: zStage 9's objects' tables as the game holds them: the schema of gen/stage9_data.c, which tools/tablegen writes
 * from the disc. data/stage9_tables.c reads them for the rest of the game (stage9_tables.h says what each is). An array's length
 * is the table's own entry count; its reader stops with a message on an index past it.
 */
#ifndef RONDO_STAGE9_DATA_H
#define RONDO_STAGE9_DATA_H

#include <stdint.h>

#include "data/frame_list.h"
#include "data/stage9_tables.h"
#include "data/video_tables.h"

#define STAGE9_SHARDS 11                /* object/stage9_chain.c SHARDS: the shards a shattering chain puts up */
#define STAGE9_RIDER_ACTS 5             /* object/stage9_walkers.c: the rider's hops 0 to 4 */
#define STAGE9_MESSAGES 4               /* object/stage9_switch.c: kind $4A's start argument is the switches so far, 0 to 3 */
#define STAGE9_RAFT_BOB_STEPS 16        /* object/stage9_rafts.c BOB_STEPS: the raft's dip steps, the table at $B91C */
#define STAGE9_BELL_PATHS 20            /* the bell's path 0 to $13 (STAGE9_BELL_PATH_END): the slope and path-end tables' words */
#define STAGE9_MESSAGE_GLYPHS 16        /* a message's glyphs, 0 to 15 (each text of the stage holds 16 pairs before its end pair) */
#define STAGE9_RIPPLE_SET_A 23          /* object/stage9_water.c: the columns of the first set (kind $31) */
#define STAGE9_RIPPLE_SET_B 20          /* and of the second (kind $33) */

typedef struct Stage9Pair {
    uint8_t first, second;
} Stage9Pair;
typedef struct Stage9Speed {
    int16_t vx, vy;
} Stage9Speed;
typedef struct Stage9Side {             /* a side's X and its X speed */
    uint16_t x;
    int16_t vx;
} Stage9Side;

/* A ripple column's cell as map words, in order (at most STAGE9_RIPPLE_CELLS_MAX, as the caller reads them). */
typedef struct Stage9Cells {
    uint8_t count;
    uint16_t words[STAGE9_RIPPLE_CELLS_MAX];
    uint8_t kinds[STAGE9_RIPPLE_CELLS_MAX];     /* the terrain kind of each word's tile */
} Stage9Cells;
typedef struct Stage9Ripple {
    int16_t dx, dy;                     /* the column's point from the object (signed) */
    Stage9Cells up, down;               /* its cell drawn pressed (up), or raised (down) */
} Stage9Ripple;

/* A message's Shift-JIS pairs, high byte first, through the pair whose high byte is 0 (it ends the text). */
typedef struct Stage9Text {
    const uint16_t *codes;              /* NULL for a text no start argument reaches */
} Stage9Text;

typedef struct Stage9Data {
    FrameList toss_lists[4];                    /* by the piece's list byte 0 to 3 (the diver's six pieces' list bytes) */
    FrameList chain_hang_list, chain_end_list, chain_swing_list;
    Stage9Shard shards[STAGE9_SHARDS];
    uint8_t shard_frames[STAGE9_SHARDS];            /* by the shard's choice 0 to 10 */
    FrameList hanger_list;
    uint8_t hanger_shed_kinds[16];
    int16_t walker_vxs[2];                      /* by its facing, 0 or 1 */
    FrameList walker_list;
    uint8_t side_waits[4];                         /* by the pick 0 to 3 */
    int16_t side_rise_speeds[4];              /* the whole Y speed (the table byte is the high byte; the low byte is 0) */
    FrameList side_list;
    int16_t raft_wave_steps[16];
    uint8_t raft_bob_steps[STAGE9_RAFT_BOB_STEPS];
    uint16_t raft_swing_amplitudes[2];         /* by the start argument 0 or 1 */
    uint16_t raft_swing_rates[2];
    FrameList bell_list;
    uint16_t bell_slopes[STAGE9_BELL_PATHS];         /* by the path 0 to $13 */
    uint16_t bell_path_ends[STAGE9_BELL_PATHS];
    uint16_t bell_path_end_before_first;        /* the word the original reads for path 0's entry (path - 1) in a byte: past the table (stage9_tables.c) */
    FrameList flyer_spin_list, flyer_wait_list;
    FrameList walker_end_list;
    Stage9Side walker_sides[2];
    uint8_t walker_heights[8];
    FrameList rider_watch_list;
    uint8_t rider_acts[16];
    Stage9Speed rider_speeds[2][STAGE9_RIDER_ACTS];     /* by facing 0 or 1, then act */
    uint8_t rider_frames[2];
    uint8_t door_frames[4];                         /* by the stage's section 0 to 3 */
    int16_t leap_vxs[8];                          /* by the distance in 32s, 0 to 7 */
    FrameList leap_list;
    uint16_t diver_spots[4];
    FrameList diver_pace_lists[2];              /* without a start argument, with one */
    Stage9Pair diver_boxes[4];                  /* X and Y of the hitbox centre, by the frame less $41 (frames $41 to $44) */
    int16_t diver_pace_speeds[2];
    int16_t diver_turn_speeds[2];
    int16_t diver_hop_speeds[29];                 /* the hop steps $CB36 to $CB52 */
    int16_t diver_dive_speeds[4];                /* by the frame less $41 */
    int16_t diver_drift_speeds[2];
    FrameList diver_lists[4];                   /* by the caller's pick 0 to 3 */
    uint8_t diver_waits[4];
    int16_t diver_leap_speeds[2];
    Stage9Piece diver_pieces[6];                /* the six pieces it bursts into */
    FrameList ambusher_list;
    Stage9Box hopper_boxes[7];                  /* by the frame less $45 (frames $45 to $4B) */
    FrameList hopper_watch_list;
    uint8_t hopper_phases[16];
    FrameList hopper_air_lists[2];              /* by the hop: 0 far, 1 near */
    FrameList hopper_rest_lists[2];
    Stage9Spark swooper_sparks[6];              /* by the spark 0 to 5 */
    FrameList swooper_lists[5];                 /* by the caller's pick 0 to 4; only the picks the callers give */
    uint8_t swooper_states[16];
    Stage9Speed swooper_rows[16];               /* by the row 0 to 15 */
    int16_t swooper_pulls[2];
    int16_t swooper_aways[2];
    uint8_t swooper_delays[8];
    Stage9Side hoverer_sides[2];                /* X and X speed by side */
    uint8_t hoverer_heights[4];
    FrameList hoverer_list;
    Stage9Speed hoverer_swoops[8];
    FrameList fall_clear_list;
    uint8_t riser_weaves[4];
    uint8_t riser_xs[8];
    uint8_t riser_ys[4];
    int16_t riser_drifts[2];
    uint16_t riser_long_waits[8];               /* by an even pick of 0 to 14 */
    FrameList riser_weave_list, riser_rise_list, riser_walk_list;
    int16_t riser_walk_vxs[2];                  /* by facing 0 or 1 */
    uint8_t riser_choices[16];
    int16_t riser_slide_vxs[2];
    FrameList riser_spawn_list;
    int16_t riser_bounce_vys[2];
    int16_t riser_drags[2];
    FrameList side_hopper_list;
    uint16_t side_hopper_xs[2];
    int16_t side_hopper_drags[2];
    FrameList switch_step_list;
    uint8_t switch_release_kinds[STAGE9_MESSAGES];   /* by the switches so far, 0 to 3 */
    uint8_t switch_release_by_item[2];
    Stage9Ripple ripple_a[STAGE9_RIPPLE_SET_A];
    Stage9Ripple ripple_b[STAGE9_RIPPLE_SET_B];
    Stage9Text message_texts[STAGE9_MESSAGES];  /* by start argument, 0 to 3 */
    TileWord message_glyph_places[STAGE9_MESSAGE_GLYPHS];   /* by the glyph 0 to 15 */
    FrameList ring_list;
    uint8_t piece_kinds[8];
} Stage9Data;

extern const Stage9Data stage9_data;

#endif
