/*
 * stage8_data.h: zStage 8's objects' tables as the game holds them: the schema of gen/stage8_data.c, which tools/tablegen writes
 * from the disc. data/stage8_tables.c reads them for the rest of the game (stage8_tables.h says what each is). An array's length
 * is every index its reader can give: the reader's own index in a byte, as the original indexed it, or the values the game's own
 * tables can pass where an index has no bound of its own (tools/tablegen/gen_stage8.c says which).
 */
#ifndef RONDO_STAGE8_DATA_H
#define RONDO_STAGE8_DATA_H

#include <stdint.h>

#include "data/frame_list.h"
#include "data/stage8_tables.h"

/* A record the lift's program loads for a kind, or none (a kind the game does not load one for). */
/* The wall's rows kind $5B eats away (object/stage8_bank0c.c ROWS): the records of the tile masks, which mask_row takes by the row 0 to $11. */
#define STAGE8_MASK_RECORDS 0x12

/* The falling blocks (kind $5D) the stage's object streams place number themselves 0 to 10 by their start argument (the largest
   start argument of those records is $0A); the block counts its number down to below 0 as it lands. */
#define STAGE8_BLOCKS 11

typedef struct Stage8OwnEntry {
    bool present;
    Stage8OwnRecord record;
} Stage8OwnEntry;

/* A block list's map entries, in the order the original wrote them. NULL where the game draws no such list. */
typedef struct Stage8CellList {
    const Stage8MapCell *cells;
    uint16_t count;
} Stage8CellList;

typedef struct Stage8Data {
    /* the leaper (kind $21) */
    FrameList leaper_list;
    uint8_t leaper_choices[16];
    Stage8Speed leaper_leaps[2][5];             /* by facing, then leap */
    uint8_t leaper_frames[2];                   /* falling, rising */

    /* the nest (kind $25) and its whip (kind $27) */
    uint8_t nest_turn_columns[128];             /* by start argument, in a byte */
    int16_t nest_bounces[128];                  /* by twice the bounce, in a byte */
    FrameList nest_open_list;
    FrameList nest_home_list;
    uint8_t nest_burst_waits[STAGE8_WHIP_PIECES];
    uint8_t whip_frames[256];
    uint16_t whip_phase_steps[4];

    FrameList decoration_list;
    FrameList grower_list;
    uint8_t grower_half_heights[256];           /* by frame less 3, in a byte */
    FrameList rider_list;

    /* the thrower (kind $36), its axe (kind $37) and its part (kind $38) */
    FrameList thrower_lists[STAGE8_THROWER_LISTS];
    uint8_t thrower_faces_in_state[256];
    int16_t thrower_walk_speeds[128];           /* by twice the way, in a byte */
    int16_t thrower_stride_speeds[128];
    uint8_t thrower_waits[256];                 /* by eight times the start argument plus the count's low three bits, in a byte */
    uint8_t thrower_moves[256];                 /* by sixteen times the start argument plus the count's low four bits, in a byte */
    Stage8Kick thrower_part_kicks[128];         /* by twice the frame less $1E, in a byte */
    int16_t thrower_bounces[128];               /* by twice the bounce, in a byte */
    uint8_t thrower_piece_counts[STAGE8_DYING_PIECES];
    Stage8Kick thrower_piece_kicks[STAGE8_DYING_PIECES];
    Stage8Kick axe_first_kicks[128];            /* by twice the throw, in a byte */
    int16_t axe_speeds[128];
    int16_t axe_lob_speeds[128];
    Stage8Ease axe_returns[64];                 /* by four times the facing, in a byte */
    int16_t part_leap_speeds[256];

    /* the bone pile (kind $3E) */
    uint8_t bones_first_frames[2];
    FrameList bones_rise_lists[2];
    int16_t bones_walk_speeds[128];             /* a word at four times the start argument's low four bits plus twice the way, in a byte */
    FrameList bones_fall_lists[16];             /* by the start argument's low four bits; only those the stage's objects have */
    FrameList bones_rise_again_lists[16];
    FrameList bones_walk_list;
    Stage8Box bones_boxes[64];                  /* by four times the frame less $5A, in a byte */

    uint8_t sections_by_side[2];

    /* the senders (kinds $46, $51), the follower (kind $55) and the roamer (kind $4F) */
    uint16_t spawner_waits[128];                /* by twice the start argument, in a byte */
    uint16_t spawner_retries[128];
    FrameList follower_lists[128];              /* by twice the pick, in a byte; only the picks a follower has */
    uint8_t sender_min_xs[256];
    uint8_t sender_min_ys[256];
    Stage8SendPlace sender_places[256];
    Stage8Offset roamer_offsets[64];            /* by four times the pick, in a byte */
    uint8_t roamer_part_delays[256];

    /* the lift's program (the stage's bank four) */
    Stage8OwnEntry own_records[128];            /* by the kind less one, in a byte doubled; only the kinds the lift's program loads */
    FrameList carrier_lists[4];
    Stage8CarrierBox carrier_boxes[256];        /* by frame less $43, in a byte */
    Stage8LiftSpeed lift_speeds[256];
    FrameList lift_list;
    Stage8LiftPiece lift_room_pieces[16];       /* by the slot, $10 to $1F */
    uint8_t block_lines[STAGE8_BLOCKS];
    uint8_t block_waits[STAGE8_BLOCKS];
    MapPlace block_tiles_places[STAGE8_BLOCKS]; /* by the number (the original's by twice it, in a byte) */

    /* the stage's bank $19 */
    uint8_t chain_waits[256];                   /* by eight times the start argument plus the link, in a byte */
    uint16_t chain_follow_speeds[256];
    uint16_t chain_swings[128];                 /* by twice the start argument, in a byte */
    int16_t chain_drops[256];
    Stage8HiddenRecord hidden_records[256];
    uint8_t hidden_keys_by_item[256];

    /* the stage's bank $0C */
    Stage8CellList block_lists[128];            /* by twice the list, in a byte; only the lists the scene draws */
    Stage8TileMask tile_masks[STAGE8_MASK_RECORDS][3];   /* by the record (the row 0 to $11), then which of its masks */
    uint16_t scene_level_words[8];
    bool scene_step_sounds;
    int16_t scene_debris_steps[16];
    Stage8Speed scene_piece_speeds[4];
    Stage8Step scene_piece_steps[128];          /* by twice the row, in a byte */

    /* the cart (kind $45) */
    uint8_t cart_wall_pushes[256];
    uint8_t cart_heights[16];

    /* the bone pillar (kind $52) */
    uint8_t pillar_hit_dx[256];                 /* by frame less $8A, in a byte */
    int16_t pillar_shifts[2];
    uint16_t pillar_waits[4];
    uint16_t pillar_turn_waits[4];
    FrameList pillar_turn_lists[2];
    uint8_t pillar_breaths[16];
    uint8_t pillar_repeats[256];
    uint8_t pillar_variants[2];
    uint8_t pillar_breath_kinds[256];
    FrameList pillar_breath_lists[256];         /* by twice the breath plus the variant, in a byte; only those a breath and variant reach */
    FrameList pillar_dying_lists[2];

    /* the flier (kind $53) and the burner (kind $54) */
    Stage8Speed flier_speeds[64];               /* by eight times the pick plus four times the facing, in a byte, over four */
    FrameList flier_lists[128];                 /* by twice the pick, in a byte; only the picks a flier has */
    int16_t burner_steps[256];
    FrameList burner_list;
    Stage8Box burner_boxes[64];                 /* by four times the frame less $9C, in a byte */

    /* the lobber (kind $40) */
    uint8_t lobber_first_waits[256];
    int16_t lobber_step_speeds[256];
    FrameList lobber_lists[4];
    uint8_t lobber_rests[4];
    int16_t lobber_leap_speeds[128];            /* by twice the way, in a byte */
    Stage8LobberPiece lobber_pieces[32];        /* by eight times the piece, in a byte */
} Stage8Data;

extern const Stage8Data stage8_data;

#endif
