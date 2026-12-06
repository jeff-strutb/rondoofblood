/*
 * stage6_b_data.h: zStage 6's second part of the objects' tables as the game holds them: the schema of gen/stage6_b_data.c, which
 * tools/tablegen writes from the disc. data/stage6_b_tables.c reads them for the rest of the game (stage6_b_tables.h says what each
 * is). An array's length is every index its reader can give: the reader's own index in a byte, as the original indexed it, or the
 * values the callers and the game's own tables can pass where an index has no bound of its own (tools/tablegen/gen_stage6_b.c says
 * which).
 */
#ifndef RONDO_STAGE6_B_DATA_H
#define RONDO_STAGE6_B_DATA_H

#include <stdint.h>

#include "data/frame_list.h"
#include "data/stage6_b_tables.h"

#define STAGE6_B_MOVE_STATES 3                  /* the entries the cave object's move table names (0 to 2) */
#define STAGE6_B_POSES 5                        /* the substates its pattern table names (1, 2 and 4): poses 0 to 4 */
#define STAGE6_B_FACING_SPEEDS 10               /* two facings and the steps 0 to 4 of a leaper's action */

typedef struct Stage6Offset {
    int16_t x, y;                       /* whole speeds */
} Stage6Offset;

typedef struct Stage6BData {
    uint16_t scroll_drift_steps[2];
    uint8_t faces_player[256];
    uint8_t flip_by_state[256];
    FrameList walk_lists[4];                            /* by phase */
    int16_t phase_walk_speeds[4];
    uint8_t move_picks[8];
    uint8_t move_states[STAGE6_B_MOVE_STATES];          /* by entry the move picks give */
    uint8_t move_waits[4];
    FrameList lunge_list;
    int8_t lunge_speeds[2];
    FrameList shout_lists[2];                           /* by whether it is above the player */
    uint8_t shout_waits[4];
    FrameList armor_list;
    FrameList pounce_list;
    int16_t pounce_speeds[4];                           /* by twice the frame less $0C plus the facing */
    FrameList flash_list;
    uint8_t arrow_cues[8];
    Stage6Offset arrow_speeds[8];                       /* by cue */
    Stage6Box partner_boxes[64];                        /* by the frame less 1, quadrupled in a byte */
    Stage6XRange x_ranges[64];                          /* by the start argument quadrupled in a byte */
    int16_t walk_way_speeds[2];
    uint8_t attack_waits[256];                          /* by the argument quadrupled plus the round's two bits, in a byte */
    int16_t jump_speeds[2];
    Stage6Velocity facing_speeds[STAGE6_B_FACING_SPEEDS];   /* by five a facing plus the step */
    uint8_t hitbox_dx[256];                             /* by the frame less $80 */
    int16_t throw_speeds[2];
    uint16_t timers[4];                                 /* the whole 16-bit values (the original held them as two bytes) */
    uint16_t angles[4];
    uint8_t drop_waits[4];
    Stage6Box hit_boxes_92[64];                         /* by the frame less $92, quadrupled in a byte */
    Stage6Box hit_boxes_ad[64];                         /* by the frame less $AD, quadrupled in a byte */
    uint8_t staggers_in_state[256];
    uint8_t pattern_substates[8];
    uint8_t pattern_poses[STAGE6_B_POSES];              /* by the substate the pattern gives */
    FrameList lunge_frames_list;
    int16_t lunge_frames_speeds[2];
} Stage6BData;

extern const Stage6BData stage6_b_data;

#endif
