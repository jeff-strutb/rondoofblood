/*
 * camera_data.h: the camera overlay's tables as the game holds them (camera_tables.h says what each is): the schema of
 * gen/camera_data.c, which tools/tablegen writes from the disc, one set for each stage route the game runs (index and secret flag,
 * as StageLoad takes them from g.stage). An array's length is every index its reader can give (tools/tablegen/gen_camera.c names
 * the domains). The block sets and the block graphics are the same for many stages, so the stages point at the one written.
 */
#ifndef RONDO_CAMERA_DATA_H
#define RONDO_CAMERA_DATA_H

#include <stdbool.h>
#include <stdint.h>

#include "data/stage_id.h"

#include "data/camera_tables.h"
#include "npce/npce.h"

#define CAMERA_STAGES 24
#define CAMERA_BLOCKS 256               /* a block is a byte */
#define CAMERA_BANKS 2                  /* the block graphics' two banks */
#define CAMERA_EFFECTS 29               /* the raster effects 0 to 28: EffectBlocks' own entries; the byte at entry 29 is code ($A4 $45 $B9 ...) */

typedef struct CameraBlockBank {
    npce_map_entry block[CAMERA_BLOCKS][CAMERA_BLOCK_WORDS];    /* each block's 16 map entries, row by row */
} CameraBlockBank;

typedef struct CameraStage {
    StageId stage;                      /* the route: the stage's level, route and secret flag */
    uint16_t offsets[2];                /* the scroll offset words */
    uint8_t effect_blocks[CAMERA_EFFECTS];
    const CameraBlockSet *block_sets;   /* by the screen map byte: the route's own sets (tools/tablegen/gen_camera.c route_set_count) */
    unsigned block_set_count;
    const CameraBlockBank *banks[CAMERA_BANKS];
} CameraStage;

extern const CameraStage camera_stages[CAMERA_STAGES];

#endif
