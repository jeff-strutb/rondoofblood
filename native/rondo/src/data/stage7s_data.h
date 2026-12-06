/*
 * stage7s_data.h: zStage 7's secret route's objects' tables as the game holds them: the schema of gen/stage7s_data.c, which
 * tools/tablegen writes from the disc (tools/tablegen/gen_stage7s.c, in the secret route's context). data/stage7s_tables.c reads
 * them for the rest of the game (stage7s_tables.h says what each is). An array's length is every index its reader can give: the
 * reader's own index in a byte, as the original indexed it, or the values the game's own code and tables can pass where an index
 * has no bound of its own (gen_stage7s.c says which).
 */
#ifndef RONDO_STAGE7S_DATA_H
#define RONDO_STAGE7S_DATA_H

#include <stdint.h>

#include "data/frame_list.h"
#include "data/stage7s_tables.h"

#define STAGE7S_LIST_SLOTS 128          /* a list pointer table's words, by the number doubled in a byte */
#define STAGE7S_CAGE_STOCKS 5           /* the player's stock, at most 4 (object/stage7s_kinds.c stage7s_kind_22) */
#define STAGE7S_ORBITERS 8              /* the boss's dying orbiters, numbered 0 to 7 (object/stage7s_boss.c send_orbiter) */

/* A boss hitbox of a frame: the picked box, or none. */
typedef struct Stage7sBossBox {
    uint8_t present;
    Stage7sHitbox box;
} Stage7sBossBox;

typedef struct Stage7sData {
    FrameList lists[S7_LISTS];                          /* by Stage7sList */
    FrameList sounded_lists[STAGE7S_LIST_SLOTS];        /* by number; only those the boss numbers */
    FrameList drifter_lists[STAGE7S_LIST_SLOTS];        /* by number; only those the boss numbers */
    FrameList ring_lists[STAGE7S_LIST_SLOTS];           /* by start argument; only those its angle table has */
    FrameList orbit_lists[STAGE7S_LIST_SLOTS];          /* by number; only those the boss numbers */
    uint8_t block_waits[256];
    uint8_t eye_shows[256];                             /* by the boss's frame */
    int16_t sounded_vx[256];
    uint8_t sounded_sounds[256];
    int16_t drifter_vx[256];
    Stage7sSpeed drifter_speeds[64];                    /* by number, four bytes each, in a byte */
    int16_t shard_steps[8];
    int16_t shard_vx[8];
    int16_t shard_vy[8];
    int16_t bouncer_vx[256];
    uint16_t bouncer_speeds[8];
    uint8_t bouncer_angles[256];
    uint8_t bouncer_half_h[256];
    uint8_t hunter_turns[4];
    uint8_t ring_angles[256];
    uint8_t orbit_angles[256];
    uint8_t cage_items[STAGE7S_CAGE_STOCKS];
    MapPlace watch_place;

    FrameList boss_lists[S7B_LISTS];                    /* by Stage7sBossList */
    uint8_t boss_frame_lists[256];                      /* by the boss's frame */
    Stage7sBossBox boss_hitboxes[256];                  /* by the frame less 1, in a byte */
    uint8_t boss_drift_waits[4];
    uint16_t boss_drift_speeds[4];
    uint8_t boss_drift_slows[8];
    uint8_t boss_drift_pauses[4];
    uint8_t boss_attacks[256];
    uint8_t boss_appear_places[8];
    uint8_t boss_orbit_angles[STAGE7S_ORBITERS];
    uint8_t boss_orbit_sounds[4];
} Stage7sData;

extern const Stage7sData stage7s_data;

#endif
