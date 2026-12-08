/*
 * stage8_data.h: zStage 8's objects' tables as the game holds them: the schema of gen/stage8_data.c, which tools/tablegen writes
 * from the disc. data/stage8_tables.c reads them for the rest of the game (stage8_tables.h says what each is). An array's length
 * is the table's own: the entries the disc has between its start and where the next table or the code begins. A reader checks its
 * index against that length and stops the run with a message past it.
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
    uint8_t nest_turn_columns[4];               /* by start argument */
    int16_t nest_bounces[4];                    /* by bounce: the words $BAEB to $BAF2 (the game reads the first three) */
    FrameList nest_open_list;
    FrameList nest_home_list;
    uint8_t nest_burst_waits[STAGE8_WHIP_PIECES];
    uint8_t whip_frames[STAGE8_WHIP_PIECES];
    uint16_t whip_phase_steps[4];

    FrameList decoration_list;
    FrameList grower_list;
    uint8_t grower_half_heights[8];             /* by frame less 3: frames 3 to 10 */
    FrameList rider_list;

    /* the thrower (kind $36), its axe (kind $37) and its part (kind $38) */
    FrameList thrower_lists[STAGE8_THROWER_LISTS];
    uint8_t thrower_faces_in_state[6];            /* by state, 0 to 5 */
    int16_t thrower_walk_speeds[2];             /* by facing */
    int16_t thrower_stride_speeds[2];
    uint8_t thrower_waits[24];                  /* by eight times the start argument (0 to 2) plus the count's low three bits */
    uint8_t thrower_moves[48];                  /* by sixteen times the start argument (0 to 2) plus the count's low four bits */
    Stage8Kick thrower_part_kicks[23];           /* by the frame less $1E: frames $1E to $34 */
    int16_t thrower_bounces[7];                 /* by bounce, 0 to 6 */
    uint8_t thrower_piece_counts[STAGE8_DYING_PIECES];
    Stage8Kick thrower_piece_kicks[STAGE8_DYING_PIECES];
    Stage8Kick axe_first_kicks[3];              /* by throw */
    int16_t axe_speeds[2];                      /* by throw (the straight ones) */
    int16_t axe_lob_speeds[8];                  /* by the distance in steps of 32 pixels */
    Stage8Ease axe_returns[2];                  /* by facing */
    int16_t part_leap_speeds[2];

    /* the bone pile (kind $3E) */
    uint8_t bones_first_frames[2];
    FrameList bones_rise_lists[2];
    int16_t bones_walk_speeds[4];               /* a word for each way, for each start argument (0 or 1) */
    FrameList bones_fall_lists[2];              /* by the start argument */
    FrameList bones_rise_again_lists[2];
    FrameList bones_walk_list;
    Stage8Box bones_boxes[7];                   /* by the frame less $5A: frames $5A to $60 */

    uint8_t sections_by_side[2];

    /* the senders (kinds $46, $51), the follower (kind $55) and the roamer (kind $4F) */
    uint16_t spawner_waits[2];                  /* by start argument */
    uint16_t spawner_retries[2];
    FrameList follower_lists[2];                /* by pick */
    uint8_t sender_min_xs[2];
    uint8_t sender_min_ys[2];
    Stage8SendPlace sender_places[65];          /* by the scroll's Y over 8: the four tables of 65 bytes $DDC4 to $DEC7 */
    Stage8Offset roamer_offsets[8];             /* by pick */
    uint8_t roamer_part_delays[STAGE8_ROAMER_PARTS];

    /* the lift's program (the stage's bank four) */
    Stage8OwnEntry own_records[96];             /* by the kind less one in 7 bits: the 96 words $AD92 to $AE51; only the kinds the lift's program loads are held */
    FrameList carrier_lists[4];
    Stage8CarrierBox carrier_boxes[15];         /* by frame less $43: frames $43 to $51 */
    Stage8LiftSpeed lift_speeds[3];             /* by state: the three bytes of each speed table */
    Stage8LiftSpeed lift_speeds_past[1];        /* state 3, which the game reads past the three-byte tables: see NOTES Reads past the table */
    FrameList lift_list;
    Stage8LiftPiece lift_room_pieces[16];       /* by the slot, $10 to $1F */
    uint8_t block_lines[STAGE8_BLOCKS];
    uint8_t block_waits[STAGE8_BLOCKS];
    uint8_t block_tile_kinds[2];                /* the terrain kinds of the block's two tiles (A, B) */
    MapPlace block_tiles_places[STAGE8_BLOCKS]; /* by the number (the original's by twice it, in a byte) */

    /* the stage's bank $19 */
    uint8_t chain_waits[24];                    /* by eight times the start argument (0 to 2) plus the link */
    uint16_t chain_follow_speeds[8];            /* by link, 0 to 7 */
    uint16_t chain_swings[3];                   /* by start argument */
    int16_t chain_drops[7];                     /* by link, 0 to 6 */
    Stage8HiddenRecord hidden_records[20];
    uint8_t hidden_keys_by_item[9];

    /* the stage's bank $0C */
    Stage8CellList block_lists[7];              /* by list: the seven words $DC5D to $DC6A */
    Stage8TileMask tile_masks[STAGE8_MASK_RECORDS][3];   /* by the record (the row 0 to $11), then which of its masks */
    uint16_t scene_level_words[8];
    bool scene_step_sounds;
    int16_t scene_debris_steps[16];
    Stage8Speed scene_piece_speeds[4];
    Stage8Step scene_piece_steps[18];           /* by row: the 18 rows $DE59 to $DE7C */

    /* the cart (kind $45) */
    uint8_t cart_wall_pushes[8];
    uint8_t cart_heights[16];

    /* the bone pillar (kind $52) */
    uint8_t pillar_hit_dx[6];                   /* by frame less $8A: frames $8A to $8F */
    uint8_t pillar_hit_dx_before_first;         /* what the original reads for frame 0 (a slot's first tick): see NOTES Reads past the table */
    int16_t pillar_shifts[2];
    uint16_t pillar_waits[4];
    uint16_t pillar_turn_waits[4];
    FrameList pillar_turn_lists[2];
    uint8_t pillar_breaths[16];
    uint8_t pillar_repeats[12];                  /* four by each breath, 0 to 2 */
    uint8_t pillar_variants[2];
    uint8_t pillar_breath_kinds[3];
    FrameList pillar_breath_lists[6];           /* the entry: the breath plus the variant (0 or 3) */
    FrameList pillar_dying_lists[2];

    /* the flier (kind $53) and the burner (kind $54) */
    Stage8Speed flier_speeds[4];                /* by twice the pick plus the facing */
    FrameList flier_lists[2];                   /* by pick */
    int16_t burner_steps[2];
    FrameList burner_list;
    Stage8Box burner_boxes[7];                  /* by frame less $9C: frames $9C to $A2 */

    /* the lobber (kind $40) */
    uint8_t lobber_first_waits[2];
    int16_t lobber_step_speeds[2];
    FrameList lobber_lists[4];
    uint8_t lobber_rests[4];
    int16_t lobber_leap_speeds[2];              /* by way */
    Stage8LobberPiece lobber_pieces[STAGE8_LOBBER_PIECES];
} Stage8Data;

extern const Stage8Data stage8_data;

#endif
