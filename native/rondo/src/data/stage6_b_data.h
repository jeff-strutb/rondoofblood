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
#define STAGE6_B_FACES_PLAYER_STATES 16         /* FACES_PLAYER $C00F to $C01E (BreakWhenHit starts at $C01F) */
#define STAGE6_B_FLIP_STATES 6                  /* FLIP_BY_STATE $C767 to $C76C (LoadThenStateByArg starts at $C76D) */
#define STAGE6_B_X_RANGES 2                     /* X_RANGES $C626 to $C62D: two four-byte rows (EnterFromScreenEdge starts at $C62E) */
#define STAGE6_B_ATTACK_WAITS 8                 /* ATTACK_WAITS $CA8F to $CA96: four waits for each of two start arguments (RunBySubstate starts at $CA97) */
#define STAGE6_B_HITBOX_DX 6                    /* HITBOX_DX $CD39 to $CD3E, frames $80 to $85 (StartKnifeThrower starts at $CD3F) */
#define STAGE6_B_HIT_BOXES_92 7                 /* BOXES_92 $D1B9 to $D1D4: 28 bytes, frames $92 to $98 (TimedListFollowParent starts at $D1D5) */
#define STAGE6_B_HIT_BOXES_AD 32                /* BOXES_AD $DC3D to $DCBC: 128 bytes, frames $AD to $CC (HitCheckThenRunState starts at $DCBD) */
#define STAGE6_B_STAGGER_STATES 16              /* STAGGER_STATES $D5C2 to $D5D1 (State8WhenHit starts at $D5D2) */

typedef struct Stage6Offset {
    int16_t x, y;                       /* whole speeds */
} Stage6Offset;

typedef struct Stage6BData {
    uint16_t scroll_drift_steps[2];
    uint8_t faces_player[STAGE6_B_FACES_PLAYER_STATES];
    uint8_t flip_by_state[STAGE6_B_FLIP_STATES];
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
    Stage6XRange x_ranges[STAGE6_B_X_RANGES];            /* by the start argument */
    int16_t walk_way_speeds[2];
    uint8_t attack_waits[STAGE6_B_ATTACK_WAITS];        /* by four times the start argument plus the round's two bits */
    int16_t jump_speeds[2];
    Stage6Velocity facing_speeds[STAGE6_B_FACING_SPEEDS];   /* by five a facing plus the step */
    uint8_t hitbox_dx[STAGE6_B_HITBOX_DX];               /* by the frame less $80 */
    int16_t throw_speeds[2];
    uint16_t timers[4];                                 /* the whole 16-bit values (the original held them as two bytes) */
    uint16_t angles[4];
    uint8_t drop_waits[4];
    Stage6Box hit_boxes_92[STAGE6_B_HIT_BOXES_92];      /* by the frame less $92 */
    Stage6Box hit_boxes_ad[STAGE6_B_HIT_BOXES_AD];      /* by the frame less $AD */
    uint8_t staggers_in_state[STAGE6_B_STAGGER_STATES];
    uint8_t pattern_substates[8];
    uint8_t pattern_poses[STAGE6_B_POSES];              /* by the substate the pattern gives */
    FrameList lunge_frames_list;
    int16_t lunge_frames_speeds[2];
} Stage6BData;

extern const Stage6BData stage6_b_data;

#endif
