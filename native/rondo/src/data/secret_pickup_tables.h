/*
 * secret_pickup_tables.h: what the secret stages' pickup (object/secret_pickup.c) differs by from one objects' overlay to the next.
 * Every secret route's overlay holds the same code (SubStepPickup05CA690 in stage 2's, the record's pickup_b.c) with its own numbers
 * and its own frame lists and pattern table; the numbers below were read from each overlay's code on the disc, and the lists and
 * the pattern table are read over the tables as the game holds them (secret_pickup_data.h, written by tools/tablegen).
 */
#ifndef RONDO_SECRET_PICKUP_TABLES_H
#define RONDO_SECRET_PICKUP_TABLES_H

#include <stdbool.h>
#include <stdint.h>

#include "data/frame_list.h"
#include "data/object_tables.h"
#include "data/video_tables.h"

/* How its start places it along X (it is put on the first screen down in every overlay). */
typedef enum SecretPickupPlace {
    PICKUP_PLACE_FIXED,                 /* at `x` on the first screen across */
    PICKUP_PLACE_LESS_SCROLL,           /* at `x` less the scroll's low byte, on the first screen across */
    PICKUP_PLACE_LEVEL                  /* at `x` (a whole level X) less the scroll's X */
} SecretPickupPlace;

typedef struct SecretPickup {
    uint8_t sprite_set;                 /* the set its start gives it; 0: it keeps its record's */
    SecretPickupPlace place;
    uint16_t x;
    uint8_t y_in_screen;
    uint8_t list;                       /* list channel 5's list (kind 2) at the start */
    uint8_t start_script, start_slot;   /* the script its start runs (kind 1), in that script slot */
    uint8_t first_scripts, first_slot;  /* the first round's scripts: the first one's number, the slot */
    uint8_t frame_after_first;          /* the frame the first round leaves it at */
    uint8_t second_scripts, second_slot;
    bool clears_raster;                 /* the second round's end clears the raster effect asked for */
    uint8_t piece_kind;                 /* the kind of the eight pieces it sends */
    uint8_t sound_frame;                /* landed, the frame it plays sound $51 on */
    uint8_t kind;                       /* the pickup's own kind: a piece whose sender no longer holds it is cleared */
    bool piece_held_far;                /* the piece's launch keeps it from being cleared far off screen (loop flags bit 1) */
} SecretPickup;

/* The pickup's numbers in `stage` (a secret route's); NULL for an overlay that has no pickup. */
const SecretPickup *secret_pickup_of(ObjectTablesStage stage);
/* The frame list it waits and plays its first round with, and the one it falls and rests with. */
FrameList secret_pickup_wait_list(ObjectTablesStage stage);
FrameList secret_pickup_fall_list(ObjectTablesStage stage);
/* The piece's (FlungObject05CB and its copies): its frame list as it flies, and speed `pick` (0 to 3) of its four X speeds and of its
   four Y speeds. */
FrameList secret_piece_fly_list(ObjectTablesStage stage);
int16_t secret_piece_vx(ObjectTablesStage stage, unsigned pick);
int16_t secret_piece_vy(ObjectTablesStage stage, unsigned pick);

#define SECRET_PICKUP_PATTERNS 8u
#define SECRET_PICKUP_PATTERN_WORDS 64u
/* Word `word` (0 to 63) of pattern `pattern` (0 to 7) its erosion wears: the pattern table's address with its low byte stepped (the
   original stepped only the low byte, so a pattern lying over a 256-word line would go round within it). */
TileWord secret_pickup_pattern_word(ObjectTablesStage stage, unsigned pattern, unsigned word);

#endif
