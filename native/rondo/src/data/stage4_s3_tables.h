/*
 * stage4_s3_tables.h: the tables of stage 4's kinds of the third slice (the record's src/rondo/object/stage04_objects_f.c and
 * _g.c, the objects' overlay at sector 07DE, runs C829 to D01C), held in data/stage4_s3_data.h. A list is the animation list a
 * kind steps (a FrameList). A word is a speed or a place, 8.8 or whole as its reader says.
 */
#ifndef RONDO_DATA_STAGE4_S3_TABLES_H
#define RONDO_DATA_STAGE4_S3_TABLES_H

#include <stdint.h>

#include "data/frame_list.h"

typedef enum Stage4S3List {
    S4S3_LIST_GHOST_DRIFT,          /* the ghost's drift (kind $2D, state 2) */
    S4S3_LIST_PICTURE_BY_RISE,      /* the picture while it rises */
    S4S3_LIST_GHOUL_WALK,           /* the ghoul's walk */
    S4S3_LIST_THROW,                /* the ghoul's throw */
    S4S3_LIST_SINK_PALE,            /* the pale one sinking away */
    S4S3_LIST_BONE,                 /* the dropped bone (kind $2F) */
    S4S3_LISTS
} Stage4S3List;
FrameList stage4_s3_list(Stage4S3List list);

/* The chain's segments (kind $35) and its emitter (kind $37). */
uint8_t stage4_s3_segment_frame(unsigned number);       /* a segment's frame by its number, 0 to 5 */
uint16_t stage4_s3_segment_pull(unsigned half);         /* the swing's acceleration word by the swing count's low two bits */
uint8_t stage4_s3_emit_kind(unsigned count);            /* the eight kinds kind $37 emits, by the count's low three bits */

/* The ghost (kind $2D). */
uint8_t stage4_s3_ghost_lives(unsigned pick);           /* its lives, by two random bits */
uint8_t stage4_s3_ghost_place_x(unsigned pick);         /* where it starts: X low byte by three random bits */
uint8_t stage4_s3_ghost_place_y(unsigned pick);         /* and Y low byte by two */
uint16_t stage4_s3_scroll_shift(unsigned direction);    /* the X shift word by the camera's direction (the speed's bit 7) */
uint16_t stage4_s3_ghost_leap(unsigned row);            /* the leap's speed word by a random row, doubled: 0 to 14 */

/* The ghoul (kind $2E) and the bone (kind $2F), by facing (0 or 1) unless said. */
uint16_t stage4_s3_walk_speed(unsigned facing_left);
uint8_t stage4_s3_attack_choice(unsigned pick);         /* the sixteen choices of what to do, by a random nibble */
uint16_t stage4_s3_leap_walk_speed(unsigned facing_left);
uint16_t stage4_s3_bounce(unsigned bounce);             /* its two bounces' Y speed words */
uint16_t stage4_s3_leap_slow(unsigned facing_left);     /* the slowing X word */
uint16_t stage4_s3_bone_speed(unsigned facing_left);

/* The bat's entry (kind $34): the speed word and the X word for each of two sides, and the Y low byte by two random bits. */
typedef struct Stage4S3Edge {
    uint16_t speed, place;
} Stage4S3Edge;
Stage4S3Edge stage4_s3_edge_side(unsigned side);
uint8_t stage4_s3_edge_row(unsigned pick);

#endif
