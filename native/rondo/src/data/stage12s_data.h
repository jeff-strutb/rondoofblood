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

#define STAGE12S_LIST_SLOTS 4           /* the twins' dying list pointer table's words: the bytes from $C0B1 to the first list (the start argument is 0 to 3) */
#define STAGE12S_FACINGS 2              /* a facing or a way: 0 or 1 */
#define STAGE12S_ROAR_SOUNDS 3          /* the roar picks are 1 to 3: the sound by pick less one ($B7AC, then code) */
#define STAGE12S_TWIN_POINTS 9          /* points 0 to 7 wander, 8 is above the boss ($BBBB to $BBDE, then code) */
#define STAGE12S_TWIN_ATTACKS 4         /* $BC1E to $BC21, then code: the pick is the boss's roar 1 to 3, so entry 0 is never read */
#define STAGE12S_BOSS_PATTERNS 6u       /* the patterns its dissolve walks: g.stream_count is set to $0006 */

typedef struct Stage12sStep {
    int16_t x, y;                       /* a step's X and Y speeds (8.8), whole pixels */
} Stage12sStep;

typedef struct Stage12sPoint {
    int16_t dx, dy;
} Stage12sPoint;

typedef struct Stage12sData {
    Stage12sStep spew_steps[8];                         /* by the direction */
    int16_t scatter_step_x[STAGE12S_FACINGS];                       /* X speeds (8.8), whole pixels */
    int16_t scatter_vy[4];
    FrameList scatter_list;
    uint8_t glow_raster[2];

    FrameList boss_lists[S12B_LISTS];                   /* by Stage12sBossList */
    int16_t boss_walk_vx[STAGE12S_FACINGS];                         /* by the way, a word each: 0 or 1 */
    int16_t boss_leap_vx[STAGE12S_FACINGS];
    int16_t boss_hop_vx[STAGE12S_FACINGS];
    uint8_t boss_roar_picks[8];
    uint8_t boss_roar_sounds[STAGE12S_ROAR_SOUNDS];
    TileWord boss_patterns[STAGE12S_BOSS_PATTERNS][STAGE12S_BOSS_PATTERN_WORDS];

    FrameList twin_lists[S12T_LISTS];                   /* by Stage12sTwinList */
    FrameList twin_dying_lists[STAGE12S_LIST_SLOTS];    /* by start argument */
    Stage12sPoint twin_points[STAGE12S_TWIN_POINTS];                     /* by the point, four bytes each */
    uint8_t twin_attack_steps[STAGE12S_TWIN_ATTACKS];
    int16_t twin_dive_dx[2];
    uint8_t twin_orbit_offsets[STAGE12S_FACINGS];
} Stage12sData;

extern const Stage12sData stage12s_data;

#endif
