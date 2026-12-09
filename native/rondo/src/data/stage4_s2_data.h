/*
 * stage4_s2_data.h: the tables of stage 4's second slice of objects (stage4_s2_tables.h) as the game holds them: the schema of
 * gen/stage4_s2_data.c, which tools/tablegen writes from the disc (tools/tablegen/gen_stage4.c). Read in stage 4's context:
 * StageLoad of stage 4, not secret (the route object/loop.c objects_stage_bind binds stage4_objects for); no scene is loaded after
 * it while the stage's objects run (a section is a stream entry, object_stream_section, and the scenes loaded after the stage's last
 * section replace the stage). data/stage4_s2_tables.c reads them for the rest of the game. An array's length is the table's own entry
 * count on the disc (gen_stage4.c gives the extent of each); a reader checks its index against it and faults past it (system/fault.h).
 */
#ifndef RONDO_STAGE4_S2_DATA_H
#define RONDO_STAGE4_S2_DATA_H

#include <stdint.h>

#include "data/frame_list.h"
#include "data/stage4_s2_tables.h"

typedef struct Stage4S2Data {
    /* the shots and the boss's parts */
    uint16_t shot_level_speeds[2];
    uint16_t shot_hop_speeds[8];                /* by the distance (a byte) in steps of 32 pixels */
    Stage4Speed shot_starts[3];
    FrameList shot_list;
    Stage4Steer steers[2];
    int16_t leap_vxs[2];
    uint16_t boss_places[2];                    /* by the section's entry less 1 */
    FrameList circle_list;
    uint8_t spark_times[16];
    int16_t spark_vxs[16];
    FrameList water_list;
    uint16_t water_levels[32];                  /* by the distance's bits 4 to 7 (a byte distance: four of them) and the wait's low three bits */
    /* the boss's tail, the burning water and the walkers */
    uint8_t tail_bobs[2];
    uint16_t tail_speeds[2];
    FrameList tail_list;
    FrameList burning_list;
    uint16_t burning_levels[8];
    uint8_t burning_times[8];
    Stage4Speed ember_speeds[8];
    uint8_t spawn_waits[8];                     /* four waits for each of the two arguments */
    uint16_t enter_places[4];                   /* by the start argument (0 or 1) and the facing */
    uint16_t walk_speeds[2];
    FrameList walk_lists[2];                    /* by the start argument (0 or 1) the stream gives kinds $28 and $29 */
    FrameList spark_list;
    /* the emitter, the entering part, the chain and the rider */
    uint16_t emit_waits[2];                    /* by the start argument */
    FrameList step_list;
    uint8_t chain_powers[6];
    uint8_t rider_places[4];
    uint16_t bounce_speeds[4];                  /* by the bounce: the table's fourth word is its own (0), the caller stops at the third bounce */
    FrameList raise_list;
    FrameList homing_list;
    /* the thrower */
    uint8_t thrower_faces[6];
    uint16_t thrower_walk_speeds[2];
    FrameList thrower_walk_list;
    uint8_t thrower_waits[24];                 /* eight for each of the three numbers */
    uint8_t thrower_moves[48];                 /* sixteen for each of the three numbers */
    FrameList thrower_lists[3];
    FrameList thrower_dash_list;
    uint16_t thrower_dash_speeds[2];
    uint16_t thrower_bounces[7];
    FrameList thrower_burning_list;
    uint8_t thrower_spark_times[8];
    Stage4Speed thrower_spark_speeds[8];
    Stage4Speed thrower_throws[23];             /* by the thrower's frame less 1 */
} Stage4S2Data;

extern const Stage4S2Data stage4_s2_data;

#endif
