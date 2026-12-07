/*
 * stage7s_data.h: zStage 7's secret route's objects' tables as the game holds them: the schema of gen/stage7s_data.c, which
 * tools/tablegen writes from the disc (tools/tablegen/gen_stage7s.c, in the secret route's context). data/stage7s_tables.c reads
 * them for the rest of the game (stage7s_tables.h says what each is). An array's length is the table's own entry count (the next
 * table or the code that follows it in the overlay, or the game's own range of the index); its reader stops with a message on an
 * index past it.
 */
#ifndef RONDO_STAGE7S_DATA_H
#define RONDO_STAGE7S_DATA_H

#include <stdint.h>

#include "data/frame_list.h"
#include "data/stage7s_tables.h"

#define STAGE7S_SOUNDED 3               /* the sounded piece's numbers 0 to 2 (the boss's summon_guard 1 and 2, the stage's list 0) */
#define STAGE7S_DRIFTERS 3              /* the side drifter's numbers 0 to 2 (the boss's send_eyes) */
#define STAGE7S_RINGS 8                 /* the ring's start arguments 0 to 7: its lists' words, between the table at $BF66 and its first list */
#define STAGE7S_ORBITS 8                /* the orbiter's numbers 0 to 7 (the boss's send_orbiter) */
#define STAGE7S_BOSS_FRAMES 80          /* the boss's frames: the frame-list table's entries ($B1B3 to $B202) and the hitbox picks' ($B292 to $B2E1) */
#define STAGE7S_ATTACKS 48              /* the boss's attack table: three health rows of 16 ($B52C to $B55B; its health starts at $5C, so rows 0 to 2) */
#define STAGE7S_CAGE_STOCKS 5           /* the player's stock, at most 4 (object/stage7s_kinds.c stage7s_kind_22) */
#define STAGE7S_ORBITERS 8              /* the boss's dying orbiters, numbered 0 to 7 (object/stage7s_boss.c send_orbiter) */

/* A boss hitbox of a frame: the picked box, or none. */
typedef struct Stage7sBossBox {
    uint8_t present;
    Stage7sHitbox box;
} Stage7sBossBox;

typedef struct Stage7sData {
    FrameList lists[S7_LISTS];                          /* by Stage7sList */
    FrameList sounded_lists[STAGE7S_SOUNDED];           /* by number */
    FrameList drifter_lists[STAGE7S_DRIFTERS];          /* by number */
    FrameList ring_lists[STAGE7S_RINGS];                /* by start argument */
    FrameList orbit_lists[STAGE7S_ORBITS];              /* by number */
    uint8_t block_waits[4];                              /* by the start argument 0 to 3 (the table at $B15D; code follows) */
    uint8_t eye_shows[64];                              /* by the boss's frame 0 to 63 (the table at $BAAF; code follows) */
    int16_t sounded_vx[2];                              /* by the facing, 0 or 1 */
    uint8_t sounded_sounds[STAGE7S_SOUNDED];          /* by the number */
    int16_t drifter_vx[2];
    Stage7sSpeed drifter_speeds[STAGE7S_DRIFTERS];      /* by number */
    int16_t shard_steps[8];
    int16_t shard_vx[8];
    int16_t shard_vy[8];
    int16_t bouncer_vx[2];
    uint16_t bouncer_speeds[8];
    uint8_t bouncer_angles[8];                         /* by the start argument 0 to 7 (the boss's bouncers & 7) */
    uint8_t bouncer_half_h[4];                         /* by the frame less $17 (frames $17 to $1A of the bouncer's list) */
    uint8_t hunter_turns[4];
    uint8_t ring_angles[STAGE7S_RINGS];
    uint8_t orbit_angles[STAGE7S_ORBITS];
    uint8_t cage_items[STAGE7S_CAGE_STOCKS];
    MapPlace watch_place;

    FrameList boss_lists[S7B_LISTS];                    /* by Stage7sBossList */
    uint8_t boss_frame_lists[STAGE7S_BOSS_FRAMES];      /* by the boss's frame */
    Stage7sBossBox boss_hitboxes[STAGE7S_BOSS_FRAMES];  /* by the frame less 1 */
    uint8_t boss_drift_waits[4];
    uint16_t boss_drift_speeds[4];
    uint8_t boss_drift_slows[8];
    uint8_t boss_drift_pauses[4];
    uint8_t boss_attacks[STAGE7S_ATTACKS];              /* by the health row (0, 16, 32) plus the attack count's low nibble */
    uint8_t boss_appear_places[8];
    uint8_t boss_orbit_angles[STAGE7S_ORBITERS];
    uint8_t boss_orbit_sounds[4];
} Stage7sData;

extern const Stage7sData stage7s_data;

#endif
