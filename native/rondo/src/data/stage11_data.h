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
    int16_t bat_charge_x[2];                    /* by facing ($B5F3) */
    uint8_t bat_state_by_distance[16];
    Stage11Speed bat_pick_speeds[16];           /* by work_i 0 to 15, four bytes a row ($B6E2 to $B722) */
    int16_t bat_pulls[2];
    int16_t bat_walk_speeds[2];
    uint8_t bat_walk_timers[8];
    Stage11BatBurst bat_pieces[STAGE11_BAT_PIECES];
    Stage11Box follow_boxes[STAGE11_FOLLOW_ROWS];
    uint8_t fall_frames[5];                     /* by work_d 0 to 4 ($C35A) */
    int16_t spin_speeds[2];                     /* by facing ($D77E) */
    FrameList spin_list;
    Stage11Box spin_boxes[8];                   /* by frame less $2C, four bytes a row: frames $2C to $33 ($D966 to $D986, the table as the reference declares it) */
    Stage11Box spin_boxes_past[2];              /* the part past it: frames $34 and $35, the last two frames of the list at $D7B2 ($D986 to $D98E, where code follows) */
    Stage11Box arm_boxes[STAGE11_ARM_ROWS];
    uint8_t copy_rows[STAGE11_COPY_BYTES];
    int16_t launch_speeds[2];                   /* by facing ($B992) */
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
    int16_t flyer_walk_speeds[2];               /* by facing ($BC96) */
    uint8_t flyer_choices[16];
    int16_t flyer_facing_speeds[2];             /* ($BD0F) */
    FrameList flyer_spit_list;
    int16_t flyer_bounce_speeds[2];
    int16_t flyer_slide_steps[2];               /* ($BDDD) */
    FrameList flyer_fall_list;
    /* kinds $26 and $28, the stage's bank four */
    uint8_t thrower_pieces[8];
    uint8_t thrower_waits[2];
    Stage11LeaperStart leaper_starts[2];
    uint8_t leaper_y[4];
    FrameList leaper_list;
    Stage11Speed leaper_leaps[8];
    /* kind $29, the carrier */
    uint16_t carrier_ranges[8];                 /* by its start argument 0 to 7 ($B112 to $B122) */
    uint16_t carrier_paces[8];                  /* ($B122 to $B132) */
    uint16_t carrier_targets[2];                /* by its direction ($B1CC) */
    int16_t carrier_steps[2];                   /* ($B1D0) */
    /* kind $3A */
    FrameList touch_lists[STAGE11_TOUCH_LISTS];
    /* kind $32 */
    int16_t leap_speeds[3];                     /* by the kind 0 to 2 ($C856 to $C85C) */
    int16_t leap_reaches[8];
    Stage11Speed leap_steps[3];                 /* by the kind 0 to 2 ($C888 to $C88E) */
    FrameList leap_list;
    Stage11Accel leap_accels[2];                /* by its second kind 0 or 1, four bytes a row ($C907 to $C90F) */
    /* kinds $33 and $35 */
    int16_t held_speeds[2];                     /* by facing ($C99B) */
    int16_t arm_speeds[2];                      /* ($D806) */
    /* kinds $38, $3C and $3E */
    FrameList wave_list;
    uint8_t piece_waits[STAGE11_SEGMENT_PIECES];
    FrameList home_list;
    uint8_t segment_frames[STAGE11_SEGMENT_PIECES]; /* by its number 0 to 5 ($D17A) */
    uint16_t segment_rates[4];
    /* kind $2B, the walker */
    uint8_t walker_faces[8];                    /* by its state 0 to 7 ($BE95) */
    FrameList walker_lists[STAGE11_WALKER_LISTS];
    int16_t walker_speeds[2];                   /* by its side ($BF5A) */
    int16_t walker_hop_speeds[2];               /* by its facing ($C01E) */
    uint8_t walker_counts[4];
    int16_t walker_step_speeds[2];              /* by its side ($C0CF) */
    FrameList walker_step_list;
    int16_t walker_leaps[8];
    FrameList walker_crouch_list;
    FrameList walker_land_list;
    int16_t walker_side_speeds[2];
    Stage11WalkerPiece walker_pieces[STAGE11_WALKER_PIECES];
    Stage11Box walker_boxes[25];                /* by its frame less $29 (frames $29 to $41, the 25 bytes at $C2B9 to $C2D2): the row table's row, resolved */
    /* kind $2F, the guard */
    uint8_t guard_faces[12];                    /* by its state 0 to $0B ($C9C0) */
    Stage11GuardWalk guard_walks[STAGE11_GUARD_WALKS];
    uint8_t guard_next_states[8];               /* by the low three bits of its picks: the pick, resolved to its state */
    uint8_t guard_waits[4];
    int16_t guard_lunges[2];                    /* by facing ($CC1A) */
    FrameList guard_lunge_list;
    uint8_t guard_stomp_waits[4];
    FrameList guard_stomp_lists[STAGE11_GUARD_STOMP_LISTS];
    FrameList guard_pace_list;
    int16_t guard_strike_speeds[4];             /* by the frame along the strike (two) and the facing: the words $CD78 to $CD80 */
    FrameList guard_strike_list;
    FrameList guard_shed_list;
    uint8_t guard_shed_counts[STAGE11_SHED_COUNTS];
    Stage11Speed guard_shed_speeds[STAGE11_SHED_COUNTS];
    /* kind $31, the keeper */
    uint8_t keeper_faces[6];                    /* by its state 0 to 5 ($C4A7) */
    Stage11Speed keeper_hold_offsets[23];       /* by its frame less $42 (frames $42 to $58, a pair each, $C95B to $C989) */
    int16_t keeper_walk_speeds[2];              /* by its side ($C587) */
    FrameList keeper_walk_list;
    uint8_t keeper_waits[8];
    uint8_t keeper_cycles[48];                  /* by its start argument 0 to 2 times 16 plus its pattern step ($C638 to $C668) */
    FrameList keeper_cast_lists[STAGE11_KEEPER_CASTS];
    FrameList keeper_step_list;
    int16_t keeper_step_speeds[2];              /* by facing ($C73E) */
    int16_t keeper_hops[7];                     /* by its hops 0 to 6 ($C782 to $C790) */
    FrameList keeper_rise_list;
    uint8_t keeper_throw_counts[STAGE11_SHED_COUNTS];
    Stage11Speed keeper_throw_speeds[STAGE11_SHED_COUNTS];
    /* kind $34, the boss */
    uint8_t boss_faces[6];                      /* by its state 0 to 5 ($D2A7) */
    Stage11Box boss_boxes[43];                  /* by its frame less 2 (frames 2 to $2C, the 43 bytes at $D2FD to $D328): the row table's row, resolved */
    Stage11Speed boss_hold_offsets[37];          /* by its frame less 2 (frames 2 to $26, a pair each, $D810 to $D85A) */
    uint8_t boss_cycles[8];
    int16_t boss_dash_speeds[2];                /* by its heading ($D477) */
    FrameList boss_walk_list;
    FrameList boss_charge_list;
    int16_t boss_charge_speeds[2];              /* by facing ($D551) */
    FrameList boss_run_list;
    int16_t boss_run_speeds[2];                 /* ($D582) */
    int16_t boss_ram_speeds[2];                 /* ($D5BB) */
    FrameList boss_ram_list;
    FrameList boss_throw_list;
    uint8_t boss_waits[4];
    FrameList boss_shed_list;
    uint8_t boss_shed_counts[STAGE11_SHED_COUNTS];
    Stage11Speed boss_shed_speeds[STAGE11_SHED_COUNTS];
} Stage11MoreData;

extern const Stage11MoreData stage11_more_data;

#endif
