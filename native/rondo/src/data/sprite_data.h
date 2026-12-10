/*
 * sprite_data.h: the object sprites' tables (WriteObjectSprites, EmitObjectSprites, src/rondo/system/layer_draw.c) as the game holds
 * them: the schema of gen/sprite_data.c, which tools/tablegen writes (gen_sprites.c).
 *
 * The original read them through pointers in the sprite code's bank ($0A, at $8000) into the banks the frame maps beside it (the
 * base bank 0 at $6000, bank 7 at $A000): what they say is what the scenes last read into those banks. The tables (the set table,
 * the mirror and least X, the draw orders) lie in the low half of bank $0A, which a scene reads whole or not at all; a stage's
 * third scene reads it after the character's scene has read the high half. So the tables are decoded once for each scene that
 * reads them, in the context it is read in (a stage's third scene, and the boss rush's scene over stage $0C's, for each character), and the game uses those of the last such
 * scene loaded. A frame or a draw order whose bytes that context did not write is unknown: what the original read there was left
 * by an earlier load, and the game must not reach it.
 */
#ifndef RONDO_SPRITE_DATA_H
#define RONDO_SPRITE_DATA_H

#include <stdint.h>

#include "data/video_tables.h"

#define SPRITE_SETS 128u                /* a set's frame table is at twice the set, in a byte */
#define SPRITE_FRAMES 256u
#define SPRITE_ORDERS 128u              /* a draw order at twice the stage value, in a byte */
#define SPRITE_SCENES 95u               /* data.h SCENES */

typedef enum SpriteKnown {
    SPRITE_UNKNOWN = 0,
    SPRITE_KNOWN
} SpriteKnown;

typedef struct SpriteFrame {
    uint8_t known;                      /* SpriteKnown */
    uint8_t count;                      /* its parts; 0 where the set or the frame has no description */
    const SpritePart *parts;
} SpriteFrame;

typedef struct SpriteOrder {
    uint8_t known;
    const uint8_t *order;               /* SPRITE_ORDER_ENTRIES objects; NULL where the table names none */
} SpriteOrder;

typedef struct SpriteTables {
    const SpriteFrame *sets[SPRITE_SETS];       /* SPRITE_FRAMES frames each; NULL: the set has no frame table (no parts) */
    uint8_t set_known[SPRITE_SETS];             /* the set's frame table pointer was written */
    uint8_t mirror_x[2], least_x[2];
    SpriteOrder orders[SPRITE_ORDERS];
} SpriteTables;

/* The tables each scene that reads them leaves, by character (the two the same but for a stage's third scene and the boss rush's
   scene, $5E, which loads over stage $0C's); NULL for a scene that does not read them. */
extern const SpriteTables *const sprite_tables_by_scene[SPRITE_SCENES][2];

#endif
