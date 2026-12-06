/*
 * stage4_a_tables.h: the tables of stage 4's kinds of the first slice (the record's stage04_objects_a.c and the routines of the
 * objects' overlay at sector 07DA to 07DB, $AA35 to $B300), held in data/stage4_a_data.h. A reader says which kind reads it and
 * how it indexes: as the original's code did, in a byte, or by the values the kind's own code can pass (a constant, a mask, or the
 * writers of the field the index comes from). An animation list is a FrameList.
 */
#ifndef RONDO_DATA_STAGE4_A_TABLES_H
#define RONDO_DATA_STAGE4_A_TABLES_H

#include <stdint.h>

#include "data/frame_list.h"

/* Speeds, 8.8. */
typedef struct Stage4Velocity {
    int16_t vx, vy;
} Stage4Velocity;

/* ---- the scene of the shattering (kind $3E) and the shards it throws (kind $3F) ---- */
/* The water level word by the wait's low three bits, while it flickers before the shatter and before the drop. */
uint16_t stage4_a_shatter_level(unsigned count);
uint16_t stage4_a_drop_level(unsigned count);

/* A shard of the $18 it throws (ThrowShards07DA): the list number it falls by, its place's X and Y low bytes, its speeds and its
   wait. */
#define STAGE4_SHARDS 0x18u
typedef struct Stage4Shard {
    uint8_t list;
    uint8_t x, y;
    int16_t vx, vy;
    uint8_t wait;
} Stage4Shard;
Stage4Shard stage4_a_shard(unsigned shard);

/* The list a falling piece steps: kind $3F by the list number its shard row gave it, kind $45 by its start argument (both in
   the byte the original's word table was indexed by, the high bit dropped). */
FrameList stage4_a_fall_list(unsigned number);
FrameList stage4_a_arg_list(unsigned arg);

/* ---- the floating lanterns (kind $42) ---- */
/* The place its X and Y low bytes return to, by the start argument. */
typedef struct Stage4LanternPlace {
    uint8_t x, y;
} Stage4LanternPlace;
Stage4LanternPlace stage4_a_lantern_place(unsigned arg);
/* Its speeds and limits by its number (the start argument's low five bits: eight bytes a number, the start argument times 8 in a
   byte). */
typedef struct Stage4Lantern {
    int16_t vx, vy;                     /* its speeds when it starts */
    uint8_t y_step;                     /* added to the Y speed each frame while it is under y_limit (the step is under a pixel, 8.8) */
    uint8_t x_step;                     /* and taken off the X speed */
    uint16_t y_limit;                   /* the Y speed's limit, 8.8 (a whole number of pixels) */
} Stage4Lantern;
Stage4Lantern stage4_a_lantern(unsigned number);

/* ---- the scene's shards (kind $45), by the start argument ---- */
uint8_t stage4_a_shard_frame(unsigned arg);
Stage4Velocity stage4_a_shard_speed(unsigned arg);      /* four bytes an argument: the start argument times 4 in a byte */

/* ---- the swinging ball (kind $47) and the links of its chain (kind $48) ---- */
int16_t stage4_a_orbit_kick(unsigned side);             /* what is added to the swing speed (8.8, whole), by the side of the player */
int16_t stage4_a_link_drop(unsigned link);              /* the Y speed a link starts with (whole pixels), by its number, 0 to 6 */
uint8_t stage4_a_link_delay(unsigned link);             /* its place in the angle history, by its number */

/* ---- the pictures (kinds $49 and $4A) ---- */
FrameList stage4_a_bob_list(void);                      /* kind $49's list */
FrameList stage4_a_wait_player_list(void);              /* kind $4A's lists */
FrameList stage4_a_fade_list(void);

/* ---- the bat that charges (kind $20) and the piece it throws (kind $21) ---- */
/* The six pieces: the wait and the life the piece starts with and its speeds, whole pixels only. */
#define STAGE4_SIX_PIECES 6
typedef struct Stage4SixPiece {
    uint8_t wait, life;
    int16_t vx, vy;
} Stage4SixPiece;
Stage4SixPiece stage4_a_six_piece(unsigned piece);
/* The lists the bat and the walker step facing the player, by the list's number: the byte offset the original used, twice the
   index. The bat's are stepped only while its state is 2 or more (StepFramesFacingPlayer), the walker's always. */
FrameList stage4_a_facing_list(unsigned number);
FrameList stage4_a_always_list(unsigned number);
int16_t stage4_a_charge_x(unsigned facing_left);        /* the charge's X speed (whole pixels), by facing */
int16_t stage4_a_charge_y(unsigned arg);                /* its Y speed, by the start argument's bits 1 to 6 (bit 7 is clear) */
Stage4Velocity stage4_a_pick_speed(unsigned row);       /* the speeds it springs away with, by the player's distance sum's low nibble */
uint8_t stage4_a_state_by_distance(unsigned nibble);    /* the state it takes by the low nibble of the player's distance */
int16_t stage4_a_pull(unsigned side);                   /* its X acceleration by the side of the player */
int16_t stage4_a_walk_speed(unsigned side);             /* the random beat walk's X speed by the side */
uint8_t stage4_a_walk_timer(unsigned pick);             /* and its eight timers */

/* ---- the walker that shoots and bursts (kind $22) ---- */
int16_t stage4_a_walk_x(unsigned way);                  /* X speed (whole pixels) by the way it goes (its facing, or the other) */
uint8_t stage4_a_fire_timer(unsigned shots);            /* its wait after a shot by the count's low two bits */
int16_t stage4_a_hop_speed(unsigned way);               /* its hop's X speed (whole pixels) by the way */
/* The six pieces it bursts into: the first two own bytes of the piece (its Faller view) and its speeds. */
typedef struct Stage4Burst {
    uint8_t list, wait;
    int16_t vx, vy;
} Stage4Burst;
Stage4Burst stage4_a_burst(unsigned piece);

#endif
