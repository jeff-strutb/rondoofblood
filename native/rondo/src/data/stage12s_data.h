/*
 * stage12s_data.h: zStage 12's secret route's objects' tables as the game holds them: the schema of gen/stage12s_data.c, which
 * tools/tablegen writes from the disc (tools/tablegen/gen_stage12s.c, in the secret route's context). data/stage12s_tables.c reads
 * them for the rest of the game (stage12s_tables.h says what each is). An array's length is every index its reader can give: the
 * reader's own index in a byte, as the original indexed it, or the values the game's own code and tables can pass where an index
 * has no bound of its own (gen_stage12s.c says which).
 */
#ifndef RONDO_STAGE12S_DATA_H
#define RONDO_STAGE12S_DATA_H

#include <stdint.h>

#include "data/frame_list.h"
#include "data/stage12s_tables.h"

#define STAGE12S_LIST_SLOTS 128         /* the twins' dying list pointer table's words, by the start argument doubled in a byte */
#define STAGE12S_BOSS_PATTERNS 6u       /* the patterns its dissolve walks: g.stream_count is set to $0006 */

typedef struct Stage12sStep {
    int16_t x, y;                       /* a step's X and Y speeds (8.8), whole pixels */
} Stage12sStep;

typedef struct Stage12sPoint {
    int16_t dx, dy;
} Stage12sPoint;

typedef struct Stage12sData {
    Stage12sStep spew_steps[8];                         /* by the direction */
    int16_t scatter_step_x[256];                        /* X speeds (8.8), whole pixels */
    int16_t scatter_vy[4];
    FrameList scatter_list;
    uint8_t glow_raster[2];

    FrameList boss_lists[S12B_LISTS];                   /* by Stage12sBossList */
    int16_t boss_walk_vx[128];                          /* by the direction, a word each, in a byte */
    int16_t boss_leap_vx[128];
    int16_t boss_hop_vx[128];
    uint8_t boss_roar_picks[8];
    uint8_t boss_roar_sounds[256];
    TileWord boss_patterns[STAGE12S_BOSS_PATTERNS][STAGE12S_BOSS_PATTERN_WORDS];

    FrameList twin_lists[S12T_LISTS];                   /* by Stage12sTwinList */
    FrameList twin_dying_lists[STAGE12S_LIST_SLOTS];    /* by start argument; only those its table has */
    Stage12sPoint twin_points[64];                      /* by the point, four bytes each, in a byte */
    uint8_t twin_attack_steps[256];
    int16_t twin_dive_dx[2];
    uint8_t twin_orbit_offsets[256];
} Stage12sData;

extern const Stage12sData stage12s_data;

#endif
