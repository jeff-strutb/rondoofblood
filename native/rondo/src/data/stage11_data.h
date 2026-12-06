/*
 * stage11_data.h: zStage 11's objects' tables as the game holds them: the schema of gen/stage11_data.c and gen/stage11_more_data.c,
 * which tools/tablegen writes from the disc. data/stage11_tables.c and data/stage11_more_tables.c read them for the rest of the game
 * (their headers say what each is). An array's length is every index its reader can give: the reader's own index in a byte, as the
 * original indexed it, or the values the code gives where the index has a bound of its own (a mask, a held row, a constant, a count).
 */
#ifndef RONDO_STAGE11_DATA_H
#define RONDO_STAGE11_DATA_H

#include <stdint.h>

#include "data/frame_list.h"
#include "data/stage11_more_tables.h"
#include "data/stage11_tables.h"

#define STAGE11_BAT_LISTS 5             /* the bat's list entries 0 to 4 (0, 1, 2 and 4 are reached) */
#define STAGE11_BAT_PIECES 6
#define STAGE11_FOLLOW_ROWS 0x14
#define STAGE11_ARM_ROWS 0x23
#define STAGE11_SHIELD_ROWS 0x2D

typedef struct Stage11Data {
    FrameList bat_lists[STAGE11_BAT_LISTS];     /* by the entry; only those the bat steps */
    int16_t bat_charge_x[256];                  /* by facing */
    uint8_t bat_state_by_distance[16];
    Stage11Speed bat_pick_speeds[64];           /* by work_i, four bytes a row in a byte */
    int16_t bat_pulls[2];
    int16_t bat_walk_speeds[2];
    uint8_t bat_walk_timers[8];
    Stage11BatBurst bat_pieces[STAGE11_BAT_PIECES];
    Stage11Box follow_boxes[STAGE11_FOLLOW_ROWS];
    uint8_t fall_frames[256];                   /* by work_d */
    int16_t spin_speeds[256];                   /* by facing */
    FrameList spin_list;
    Stage11Box spin_boxes[64];                  /* by frame less $2C, four bytes a row in a byte */
    Stage11Box arm_boxes[STAGE11_ARM_ROWS];
    uint8_t copy_rows[STAGE11_COPY_BYTES];
    int16_t launch_speeds[128];                 /* by facing doubled in a byte */
    FrameList launch_list;
    FrameList pass_list;
    Stage11Box shield_boxes[STAGE11_SHIELD_ROWS];
} Stage11Data;

extern const Stage11Data stage11_data;

#define STAGE11_FLYER_EDGE_ROWS 3
#define STAGE11_TOUCH_LISTS 2
#define STAGE11_WALKER_LISTS 2
#define STAGE11_GUARD_WALKS 4
#define STAGE11_GUARD_STOMP_LISTS 2
#define STAGE11_KEEPER_CASTS 3
#define STAGE11_WALKER_PIECES 8
#define STAGE11_SEGMENT_PIECES 6

typedef struct Stage11MoreData {
    /* kind $25, the flyer */
    uint8_t flyer_waits[4];
    uint16_t flyer_edge_x[STAGE11_FLYER_EDGE_ROWS][8];
    uint8_t flyer_edge_y[4];
    uint16_t flyer_weave_waits[8];
    FrameList flyer_weave_list;
    FrameList flyer_rise_list;
    FrameList flyer_walk_list;
    int16_t flyer_walk_speeds[128];             /* by facing doubled in a byte */
    uint8_t flyer_choices[16];
    int16_t flyer_facing_speeds[128];
    FrameList flyer_spit_list;
    int16_t flyer_bounce_speeds[2];
    int16_t flyer_slide_steps[128];
    FrameList flyer_fall_list;
    /* kinds $26 and $28, the stage's bank four */
    uint8_t thrower_pieces[8];
    uint8_t thrower_waits[2];
    Stage11LeaperStart leaper_starts[2];
    uint8_t leaper_y[4];
    FrameList leaper_list;
    Stage11Speed leaper_leaps[8];
    /* kind $29, the carrier */
    uint16_t carrier_ranges[128];               /* by its start argument doubled in a byte */
    uint16_t carrier_paces[128];
    uint16_t carrier_targets[128];              /* by its direction doubled in a byte */
    int16_t carrier_steps[128];
    /* kind $3A */
    FrameList touch_lists[STAGE11_TOUCH_LISTS];
    /* kind $32 */
    int16_t leap_speeds[128];                   /* by the kind doubled in a byte */
    int16_t leap_reaches[8];
    Stage11Speed leap_steps[128];
    FrameList leap_list;
    Stage11Accel leap_accels[64];               /* by its second kind, four bytes a row in a byte */
    /* kinds $33 and $35 */
    int16_t held_speeds[256];
    int16_t arm_speeds[128];
    /* kinds $38, $3C and $3E */
    FrameList wave_list;
    uint8_t piece_waits[STAGE11_SEGMENT_PIECES];
    FrameList home_list;
    uint8_t segment_frames[256];                /* by its number */
    uint16_t segment_rates[4];
    /* kind $2B, the walker */
    uint8_t walker_faces[256];                  /* by its state */
    FrameList walker_lists[STAGE11_WALKER_LISTS];
    int16_t walker_speeds[256];                 /* by its side */
    int16_t walker_hop_speeds[256];             /* by its facing */
    uint8_t walker_counts[4];
    int16_t walker_step_speeds[256];            /* by its side */
    FrameList walker_step_list;
    int16_t walker_leaps[8];
    FrameList walker_crouch_list;
    FrameList walker_land_list;
    int16_t walker_side_speeds[2];
    Stage11WalkerPiece walker_pieces[STAGE11_WALKER_PIECES];
    Stage11Box walker_boxes[256];               /* by its frame less $29 in a byte: the row table's row, resolved */
    /* kind $2F, the guard */
    uint8_t guard_faces[256];                   /* by its state */
    Stage11GuardWalk guard_walks[STAGE11_GUARD_WALKS];
    uint8_t guard_next_states[8];               /* by the low three bits of its picks: the pick, resolved to its state */
    uint8_t guard_waits[4];
    int16_t guard_lunges[256];                  /* by facing */
    FrameList guard_lunge_list;
    uint8_t guard_stomp_waits[4];
    FrameList guard_stomp_lists[STAGE11_GUARD_STOMP_LISTS];
    FrameList guard_pace_list;
    int16_t guard_strike_speeds[128];           /* the word at four bytes a frame and two a facing, in a byte */
    FrameList guard_strike_list;
    FrameList guard_shed_list;
    uint8_t guard_shed_counts[STAGE11_SHED_COUNTS];
    Stage11Speed guard_shed_speeds[STAGE11_SHED_COUNTS];
    /* kind $31, the keeper */
    uint8_t keeper_faces[256];                  /* by its state */
    Stage11Speed keeper_hold_offsets[128];       /* by its frame less $42, doubled in a byte */
    int16_t keeper_walk_speeds[128];            /* by its side doubled in a byte */
    FrameList keeper_walk_list;
    uint8_t keeper_waits[8];
    uint8_t keeper_cycles[256];                 /* by its start argument times 16 plus its pattern step, in a byte */
    FrameList keeper_cast_lists[STAGE11_KEEPER_CASTS];
    FrameList keeper_step_list;
    int16_t keeper_step_speeds[128];            /* by facing doubled in a byte */
    int16_t keeper_hops[128];                   /* by its hops doubled in a byte */
    FrameList keeper_rise_list;
    uint8_t keeper_throw_counts[STAGE11_SHED_COUNTS];
    Stage11Speed keeper_throw_speeds[STAGE11_SHED_COUNTS];
    /* kind $34, the boss */
    uint8_t boss_faces[256];                    /* by its state */
    Stage11Box boss_boxes[256];                 /* by its frame less 2 in a byte: the row table's row, resolved */
    Stage11Speed boss_hold_offsets[128];         /* by its frame less 2, doubled in a byte */
    uint8_t boss_cycles[8];
    int16_t boss_dash_speeds[256];              /* by its heading */
    FrameList boss_walk_list;
    FrameList boss_charge_list;
    int16_t boss_charge_speeds[256];            /* by facing */
    FrameList boss_run_list;
    int16_t boss_run_speeds[256];
    int16_t boss_ram_speeds[256];
    FrameList boss_ram_list;
    FrameList boss_throw_list;
    uint8_t boss_waits[4];
    FrameList boss_shed_list;
    uint8_t boss_shed_counts[STAGE11_SHED_COUNTS];
    Stage11Speed boss_shed_speeds[STAGE11_SHED_COUNTS];
} Stage11MoreData;

extern const Stage11MoreData stage11_more_data;

#endif
