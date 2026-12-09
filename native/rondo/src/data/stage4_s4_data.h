/*
 * stage4_s4_data.h: the tables of stage 4's fourth slice of objects (stage4_s4_tables.h) as the game holds them: the schema of
 * gen/stage4_s4_data.c, which tools/tablegen writes from the disc (tools/tablegen/gen_stage4.c). Read in stage 4's context:
 * StageLoad of stage 4, not secret (the route object/loop.c objects_stage_bind binds stage4_objects for); no scene is loaded after
 * it while the stage's objects run (a section is a stream entry, object_stream_section, and the scenes loaded after the stage's last
 * section replace the stage). data/stage4_s4_tables.c reads them for the rest of the game. An array's length is the table's own entry
 * count on the disc (gen_stage4.c gives the extent of each); a reader checks its index against it and faults past it (system/fault.h).
 */
#ifndef RONDO_STAGE4_S4_DATA_H
#define RONDO_STAGE4_S4_DATA_H

#include <stdint.h>

#include "data/frame_list.h"
#include "data/stage4_s4_tables.h"

typedef struct Stage4S4Data {
    FrameList lists[S4S4_LISTS];                /* by Stage4S4List */
    Stage4Dive dives[8];
    uint8_t break_frames[2];
    uint8_t break_waits[2];
    uint8_t break_load_waits[2];
    uint8_t break_become_kinds[2];
    Stage4BreakBox break_sizes[2];
    Stage4BreakOffset break_offsets[2];
    uint8_t torch_scripts[2];
    uint8_t chain_slot_values[STAGE4_CHAIN_SLOTS];  /* by slot, from STAGE4_CHAIN_FIRST_SLOT */
    uint8_t chain_tiles[32];
    uint8_t chain_kinds[32];            /* the terrain kind of each of those tiles */
} Stage4S4Data;

extern const Stage4S4Data stage4_s4_data;

#endif
