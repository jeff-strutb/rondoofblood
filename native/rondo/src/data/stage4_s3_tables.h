/*
 * stage4_s3_tables.h: the tables of stage 4's kinds of the third slice (the record's src/rondo/object/stage04_objects_f.c and
 * _g.c, the objects' overlay at sector 07DE, runs C829 to D01C). They lie in the banks the stage's scenes loaded and are read by
 * what they are; a place never leaves this area. A list is the animation list a kind steps (pairs of a hold and a frame, ended
 * by a hold of 0). A word is as the original stored it: low byte first.
 */
#ifndef RONDO_DATA_STAGE4_S3_TABLES_H
#define RONDO_DATA_STAGE4_S3_TABLES_H

#include <stdint.h>

typedef enum Stage4S3List {
    S4S3_LIST_GHOST_DRIFT,          /* the ghost's drift (kind $2D, state 2) */
    S4S3_LIST_PICTURE_BY_RISE,      /* the picture while it rises */
    S4S3_LIST_GHOUL_WALK,           /* the ghoul's walk */
    S4S3_LIST_THROW,                /* the ghoul's throw */
    S4S3_LIST_SINK_PALE,            /* the pale one sinking away */
    S4S3_LIST_BONE                  /* the dropped bone (kind $2F) */
} Stage4S3List;
const uint8_t *stage4_s3_list(Stage4S3List list);

typedef enum Stage4S3Table {
    S4S3_SEGMENT_FRAMES,            /* a chain segment's frame by its number (kind $35), 6 bytes */
    S4S3_SEGMENT_PULLS,             /* the swing's acceleration words by half (kind $35) */
    S4S3_EMIT_KINDS,                /* the eight kinds kind $37 emits */
    S4S3_GHOST_LIVES,               /* the ghost's lives (4) */
    S4S3_GHOST_PLACE_X,             /* where a ghost starts: eight X (low bytes) */
    S4S3_GHOST_PLACE_Y,             /* and four Y */
    S4S3_SCROLL_SHIFTS,             /* the X shift words by the camera's direction (2) */
    S4S3_GHOST_LEAPS,               /* the leap's speed pairs, high byte first (8) */
    S4S3_WALK_SPEEDS,               /* the ghoul's walking X speed words by facing (2) */
    S4S3_ATTACK_CHOICES,            /* the ghoul's sixteen choices of what to do */
    S4S3_LEAP_WALK_SPEEDS,          /* its X speed words by facing for a leap (2) */
    S4S3_BOUNCES,                   /* its two bounces' Y speed words */
    S4S3_LEAP_SLOWS,                /* the slowing X words by facing (2) */
    S4S3_BONE_SPEEDS,               /* the bone's X speed words by facing (2) */
    S4S3_EDGE_SIDES,                /* the bat's entry: speed word and X word for each of two sides */
    S4S3_EDGE_ROWS                  /* and four Y */
} Stage4S3Table;
uint8_t stage4_s3_byte(Stage4S3Table table, unsigned index);
/* The word `index` of a table: its bytes 2 x index and 2 x index + 1, low first. */
uint16_t stage4_s3_word(Stage4S3Table table, unsigned index);

#endif
