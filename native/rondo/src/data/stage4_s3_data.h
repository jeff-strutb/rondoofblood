/*
 * stage4_s3_data.h: the tables of stage 4's third slice of objects (stage4_s3_tables.h) as the game holds them: the schema of
 * gen/stage4_s3_data.c, which tools/tablegen writes from the disc (tools/tablegen/gen_stage4.c). Read in stage 4's context:
 * StageLoad of stage 4, not secret (the route object/loop.c objects_stage_bind binds stage4_objects for); no scene is loaded after
 * it while the stage's objects run (a section is a stream entry, object_stream_section, and the scenes loaded after the stage's last
 * section replace the stage). data/stage4_s3_tables.c reads them for the rest of the game. An array's length is every index its
 * reader can give (gen_stage4.c gives the reason for each).
 */
#ifndef RONDO_STAGE4_S3_DATA_H
#define RONDO_STAGE4_S3_DATA_H

#include <stdint.h>

#include "data/frame_list.h"
#include "data/stage4_s3_tables.h"

typedef struct Stage4S3Data {
    FrameList lists[S4S3_LISTS];                /* by Stage4S3List */
    uint8_t segment_frames[6];
    uint16_t segment_pulls[4];
    uint8_t emit_kinds[8];
    uint8_t ghost_lives[4];
    uint8_t ghost_place_x[8];
    uint8_t ghost_place_y[4];
    uint16_t scroll_shifts[2];
    uint16_t ghost_leaps[8];                    /* by a random row doubled and masked to 14 */
    uint16_t walk_speeds[2];
    uint8_t attack_choices[16];
    uint16_t leap_walk_speeds[2];
    uint16_t bounces[2];
    uint16_t leap_slows[2];
    uint16_t bone_speeds[2];
    Stage4S3Edge edge_sides[2];
    uint8_t edge_rows[4];
} Stage4S3Data;

extern const Stage4S3Data stage4_s3_data;

#endif
