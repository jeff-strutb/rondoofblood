/*
 * player_object_data.h: the tables of the objects Richter owns as the game holds them: the schema of gen/player_object_data.c,
 * which tools/tablegen/gen_player_object.c writes from the disc (the player overlay, which the extraction readers load
 * themselves: scene 0's first read). data/player_object_tables.c reads them for the rest of the game
 * (player_object_tables.h says what each is). An array's length is every index the game can give its reader, and the reason is
 * written at each; a reader is a fault (system/fault.h) for an index past it.
 *
 * Domains used below (each from the code that reads the table):
 *   state: Richter's state is 0 to 12 (see player_data.h).
 *   facing: 0 or 1 (see player_data.h).
 *   slot: the objects of slots 3 to 15 run by their kind (player_objects.c object_by_kind) and slots 1 and 2 as companions, so
 *     an index by the slot is 0 to 15, and a byte of arithmetic on a slot less 4 over slots 3 to 15 is 0 to 47 and $FC to $FF.
 */
#ifndef RONDO_PLAYER_OBJECT_DATA_H
#define RONDO_PLAYER_OBJECT_DATA_H

#include <stdint.h>

#include "data/player_object_tables.h"

#define PLAYER_OBJECT_STATES 13
#define PLAYER_OBJECT_FACINGS 2
#define PLAYER_OBJECT_SLOTS 16          /* slots 0 to 15 */
#define PLAYER_KIND11_WOBBLES 8         /* RichterKind11Wobble 0xCF57 to RichterKind11WobbleSteps 0xCF5F: facing (0, 1) plus a wobble step 0 to 6 */
#define PLAYER_KIND11_WOBBLE_STEPS 16   /* the speed's high byte 0 to 15 (player_crashes.c:531: speed from $0100 to $0F00) */
#define PLAYER_KIND13_LISTS 7           /* RichterKind13Lists 0xDD48 to RichterFrameHitboxes 0xDD56: 7 words, by frame less $6E */
#define PLAYER_COMPANION_PLACES 8       /* the sixteen bytes as eight (across, down) pairs */
#define PLAYER_KIND6_TIMERS 12          /* RichterKind6Timers 0xCAB7: two bytes by slot less 4, slots 4 to 15 */
#define PLAYER_KIND6_PLACES 12          /* RichterKind6Places 0xCA87 to 0xCAB7: four bytes by slot less 4 */
#define PLAYER_KIND14_PLACES 16

typedef struct PlayerObjectData {
    /* ---- bytes ---- */
    PlayerCompanionPlace companion_places[PLAYER_COMPANION_PLACES]; /* by (slot less 1) of slots 1, 2 plus the by-state table's 0, 2, 4, 6 (the original's byte offsets halved) */
    uint8_t companion_place_by_state[PLAYER_OBJECT_STATES];         /* by state: the pair's number, the original's byte offset (0, 4, 8, $0C) halved */
    uint8_t kind3_edge_screens[PLAYER_OBJECT_FACINGS];
    uint8_t kind3_animations[16];                                   /* by the high nibble of its count, which is emptied at $FF */
    int8_t kind3_top_speeds[PLAYER_OBJECT_FACINGS];                 /* the high byte of the X speed it eases to, by facing */
    PlayerKind6Timers kind6_timers[PLAYER_KIND6_TIMERS];            /* by slot less 4 */
    uint8_t kind7_frames[PLAYER_OBJECT_STATES];                     /* by state */
    int8_t kind11_wobble[PLAYER_KIND11_WOBBLES];                    /* the angle's step, by facing plus the wobble step */
    uint8_t kind11_wobble_steps[PLAYER_KIND11_WOBBLE_STEPS];        /* by the high byte of the speed, a 16-bit word */
    uint8_t kind11_angles[PLAYER_OBJECT_SLOTS];                     /* by slot */
    uint8_t kind6_angles[PLAYER_OBJECT_SLOTS];
    uint8_t kind8_delays[PLAYER_OBJECT_SLOTS];
    uint8_t kind15_frames[4];                                       /* by ((slot & 1) ^ wave counter) & 3 */
    uint8_t kind17_attributes[2];                                   /* by bit 0 of the wave counter */
    uint8_t kind18_sounds[2];                                       /* by bit 7 of the X low byte */
    uint8_t kind20_angles[PLAYER_OBJECT_SLOTS];                     /* by slot */
    /* ---- words ---- */
    int16_t kind3_deflect_speeds[PLAYER_OBJECT_FACINGS];            /* kind 3's X speed after a deflection (8.8), by facing */
    uint16_t kind6_places_x[PLAYER_KIND6_PLACES];                   /* the pixel X of the place of slot less 4 */
    uint16_t kind6_places_y[PLAYER_KIND6_PLACES];                   /* the pixel Y of the same places */
    uint16_t kind14_drops_y[PLAYER_KIND14_PLACES];                  /* the pixel Y of the drop's place, 0 to 15 */
    uint16_t kind14_drops_x[PLAYER_KIND14_PLACES];                  /* the pixel X of the same places (the wobble is added by the caller) */
    int16_t kind3_eases[PLAYER_OBJECT_FACINGS];                    /* by facing */
    int16_t kind5_speeds_y[9];                                     /* by slot less 5 of kind 5's slots 5 to 13 (5, 8 and 11, and the two after each) */
    int16_t bounce_speeds_x[PLAYER_OBJECT_FACINGS];
    int16_t kind4_wall_reach[PLAYER_OBJECT_FACINGS];
    int16_t kind12_across[PLAYER_OBJECT_FACINGS];
    int16_t kind12_drops[11];                                      /* by slot less 5 of kind $0C's slots 5 to 15 (the first free slot from 5) */
    int16_t kind13_reach_a[PLAYER_OBJECT_FACINGS];
    int16_t kind13_reach_b[PLAYER_OBJECT_FACINGS];
    int16_t kind19_pulls[PLAYER_OBJECT_FACINGS];
    /* ---- the lists ---- */
    const PlayerAnimEntry *animations;                              /* by animation number, found by search: only those the objects start */
    unsigned animation_count;
    Kind13List kind13_lists[PLAYER_KIND13_LISTS];                   /* by frame less $6E: the seven frames the blade shows */
} PlayerObjectData;

extern const PlayerObjectData player_object_data;

#endif
