/*
 * secret_pickup_data.h: the secret stages' pickup's tables as the game holds them (secret_pickup_tables.h says what each is): the
 * schema of gen/secret_pickup_data.c, which tools/tablegen writes from the disc, one set for each objects' overlay that has the
 * pickup (the secret routes' and stage 16's), by the overlay the caller names. An array's length is every index its reader can
 * give (tools/tablegen/gen_secret_pickup.c names the domains).
 */
#ifndef RONDO_SECRET_PICKUP_DATA_H
#define RONDO_SECRET_PICKUP_DATA_H

#include <stdint.h>

#include "data/frame_list.h"
#include "data/secret_pickup_tables.h"
#include "data/video_tables.h"

#define SECRET_PIECE_SPEEDS 4           /* the piece's pick is two bits */

typedef struct SecretPickupTables {
    FrameList wait_list;
    FrameList fall_list;
    FrameList fly_list;
    int16_t piece_vx[SECRET_PIECE_SPEEDS];
    int16_t piece_vy[SECRET_PIECE_SPEEDS];
    TileWord pattern_words[SECRET_PICKUP_PATTERNS][SECRET_PICKUP_PATTERN_WORDS];
} SecretPickupTables;

/* By ObjectTablesStage: NULL for an overlay that has no pickup. */
extern const SecretPickupTables *const secret_pickup_tables[OBJECT_TABLES_STAGES];

#endif
