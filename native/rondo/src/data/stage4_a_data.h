/*
 * stage4_a_data.h: the tables of stage 4's kinds of the first slice (stage4_a_tables.h) as the game holds them: the schema of
 * gen/stage4_a_data.c, which tools/tablegen writes from the disc (tools/tablegen/gen_stage4.c). Read in stage 4's context: StageLoad
 * of stage 4, not secret (the route object/loop.c objects_stage_bind binds stage4_objects for); no scene is loaded after it
 * while the stage's objects run (a section is a stream entry, object_stream_section, and the scenes loaded after the stage's last
 * section replace the stage). data/stage4_a_tables.c reads them for the rest of the game. An array's length is the table's own
 * entry count (as the original's tables lie on the disc: the next table or code starts where each ends); a reader checks its
 * index against it.
 */
#ifndef RONDO_STAGE4_A_DATA_H
#define RONDO_STAGE4_A_DATA_H

#include <stdint.h>

#include "data/frame_list.h"
#include "data/stage4_a_tables.h"

#define STAGE4_LINKS 7                  /* the swinging ball's links, numbered 0 to 6 (stage4_a.c kind $47) */
#define STAGE4_FACING_LISTS 5           /* the bat's lists: numbers 0, 4, 2 and 8 over two */
#define STAGE4_ALWAYS_LISTS 4           /* the walker's: numbers 0, 2, 4 and 6 over two */

typedef struct Stage4AData {
    uint16_t shatter_levels[8];
    uint16_t drop_levels[8];
    Stage4Shard shards[STAGE4_SHARDS];
    FrameList fall_lists[6];                    /* by list number 0 to 5 (the shard rows' numbers: the original's word table at twice it) */
    Stage4LanternPlace lantern_places[4];       /* by the start argument 0 to 3 (the original's bytes at twice it) */
    Stage4Lantern lanterns[4];                  /* by the start argument 0 to 3 (the original's eight bytes at eight times it) */
    uint8_t shard_frames[4];                    /* by the start argument 0 to 3 */
    Stage4Velocity shard_speeds[4];             /* by the start argument 0 to 3 (the original's four bytes at four times it) */
    FrameList arg_lists[4];                     /* by the start argument 0 to 3 (the original's word at twice it) */
    int16_t orbit_kicks[2];                     /* the speed's whole part in the high byte */
    int16_t link_drops[STAGE4_LINKS];
    uint8_t link_delays[STAGE4_LINKS];
    FrameList bob_list;
    FrameList wait_player_list;
    FrameList fade_list;
    Stage4SixPiece six_pieces[STAGE4_SIX_PIECES];
    FrameList facing_lists[STAGE4_FACING_LISTS];    /* by the number; the one number 3 would pick is none of the game's */
    int16_t charge_x[2];
    int16_t charge_y[2];                        /* by the start argument's bits 1 to 6: the chargers' arguments are 0 and 2 */
    Stage4Velocity pick_speeds[16];
    uint8_t state_by_distance[16];
    int16_t pulls[2];
    int16_t walk_speeds[2];
    uint8_t walk_timers[8];
    FrameList always_lists[STAGE4_ALWAYS_LISTS];
    int16_t walk_x[2];
    uint8_t fire_timers[4];
    int16_t hop_speeds[2];
    Stage4Burst bursts[STAGE4_SIX_PIECES];
} Stage4AData;

extern const Stage4AData stage4_a_data;

#endif
