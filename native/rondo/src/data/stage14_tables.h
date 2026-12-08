/*
 * stage14_tables.h: the tables of zStage 14's objects' overlay (sector 1619), held in data/stage14_data.h. A reader says which
 * routine reads it.
 */
#ifndef RONDO_DATA_STAGE14_TABLES_H
#define RONDO_DATA_STAGE14_TABLES_H

#include <stdbool.h>
#include <stdint.h>

#include "data/frame_list.h"
#include "data/video_places.h"

/* A word pair the original held as four bytes, a record each: a point's X and Y, or two speeds. */
typedef struct Stage14Point {
    uint16_t x, y;
} Stage14Point;
typedef struct Stage14Speed {
    int16_t vx, vy;
} Stage14Speed;
typedef struct Stage14BlockBox {                        /* kind $4E's hit box: offsets (signed) and half sizes */
    int8_t dx, dy;
    uint8_t half_w, half_h;
} Stage14BlockBox;

/* ---- the frame lists (pairs of frames to hold and a graphic, ended by a hold of 0) ---- */
typedef enum Stage14List {
    S14_LIST_BOB_UNTIL,                 /* $B298: the flier's bob while it waits */
    S14_LIST_BOB_COUNT,                 /* $B2D9: and while it counts */
    S14_LIST_WAIT_STEP,                 /* $B399 */
    S14_LIST_HEAD_POINT,                /* $B52A */
    S14_LIST_SPIT,                      /* $B3AE */
    S14_LIST_SCATTER,                   /* $B5A2 */
    S14_LIST_HEAD,                      /* $B70D */
    S14_LIST_LEAP,                      /* $B867: the leaper's fall */
    S14_LIST_PACE,                      /* $BBEF: the big walker's pace */
    S14_LIST_PACE_WAIT,                 /* $BC11 */
    S14_LIST_STRIKE,                    /* $BD09: its swing, which sounds at its step 9 */
    S14_LIST_SPIT_ROW,                  /* $BD9E: its spit */
    S14_LIST_HOP,                       /* $BE5D: the hopper's fall */
    S14_LIST_DRAGON_WAIT,               /* $C0B2: kind $4A shown while it waits */
    S14_LIST_DRAGON_DIVE,               /* $C0DB: and as it calls its bat */
    S14_LIST_DRAGON_FLY,                /* $C1D0: flying */
    S14_LIST_DRAGON_SWOOP,              /* $C238: the swoop, the shots and the rise */
    S14_LIST_DRAGON_LAUNCH,             /* $C351: the toss of the player */
    S14_LIST_DRAGON_FALL,               /* $C42D: falling */
    S14_LIST_BAT,                       /* $C46A: kind $4B's flight */
    S14_LIST_SPARK,                     /* $C4FE: kind $4C's flight */
    S14_LIST_BRUTE_WALK,                /* $C695: kind $4D's walk */
    S14_LIST_BRUTE_LUNGE,               /* $C766: its lunge */
    S14_LIST_BRUTE_SLIDE,               /* $C80C: its slide */
    S14_LIST_BRUTE_BURST,               /* $C86A: its bursting */
    S14_LIST_RISER,                     /* $CE0E: kind $22's rise */
    S14_LIST_BIRD,                      /* $CA52: the swooping bird's */
    S14_LIST_CRYSTAL_UP,                /* $D045: kinds $3F and $40 (and a lift's when its start argument is not 0) */
    S14_LIST_CRYSTAL_DOWN,              /* $D05D: and a lift's when it is 0 */
    S14_LISTS
} Stage14List;
FrameList stage14_list(Stage14List which);
FrameList stage14_lift_list(unsigned arg);              /* $D0F7: kind $24's list by its start argument (0 or 1) */

/* ---- the kinds from $2B to $34 ---- */
uint16_t stage14_point_x(unsigned point);       /* $B49E: the eight points the flier heads for, X then Y, a word each */
uint16_t stage14_point_y(unsigned point);
int16_t stage14_scatter_step(unsigned facing);          /* $B58D: the X speed (8.8) by facing: the table's high byte, a whole pixel speed */
uint8_t stage14_scatter_angle(unsigned facing);         /* $B58F */
uint8_t stage14_scatter_heading(unsigned facing);       /* $B591 */
int16_t stage14_piece_vx(unsigned pick);                /* $B773: four bytes a piece, the X speed then the Y speed (words) */
int16_t stage14_piece_vy(unsigned pick);


/* ---- the kinds from $35 to $37 (the crawler, its leaping brother and what it breaks into) ---- */
FrameList stage14_face_list(unsigned index);       /* $B831: the lists of FaceAndAnimate by its number (0 to 3), a pointer each */
int16_t stage14_drift_speed(unsigned side);             /* $B81A: its X speed by the side of the player (0 or 1): a whole pixel speed */
uint8_t stage14_throw_wait(unsigned count);             /* $B930: the wait after a throw by its count's low two bits */
int16_t stage14_leap_across_speed(unsigned index);      /* $B97B: its leap's X speed: a whole pixel speed */
typedef struct Stage14Fragment {                        /* $B9E9: eight bytes a piece of the crawler that breaks */
    uint8_t wait, frames;
    int16_t vx, vy;
} Stage14Fragment;
Stage14Fragment stage14_fragment(unsigned piece);
int16_t stage14_leap_vx(unsigned pick);                 /* $BA54: the X speed by the distance over 32 (words) */
FrameList stage14_toss_list(unsigned index);       /* $BABC: a pointer each */

/* ---- kind $47, the big walker, and what it makes ---- */
int16_t stage14_pace_speed(unsigned facing);            /* $BBFE: its X speed by its facing: a whole pixel speed */
int16_t stage14_walk_speed(unsigned side);              /* $BC5F: and while it steps toward or away */
FrameList stage14_walk_list(unsigned index);       /* $BC61: the lists of its steps, by the state less 4, a pointer each */
uint8_t stage14_walker_sound(unsigned pick);            /* $BB18: the sound of its hit by its place 7 */
uint8_t stage14_walker_health(unsigned pick);           /* $BB8B: its health by the start argument's high nibble */
typedef struct Stage14Row { uint8_t first, end; } Stage14Row;
Stage14Row stage14_row(unsigned pick);                  /* $BDEE: the start arguments of the pieces it starts (first, one past last) */
typedef struct Stage14Box { int8_t dx, dy; } Stage14Box;      /* offsets, signed */
Stage14Box stage14_partner_box(unsigned frame_less_10); /* $BF6F: its partner's box offset by the frame $10 to $16 */
int16_t stage14_hop_step(unsigned facing);              /* $BE2C: its X speed by facing: a whole pixel speed */
int16_t stage14_hop_vx(unsigned pick);                  /* $BE2E: words */
int16_t stage14_shard_vx(unsigned arg);                 /* $BEB0: four bytes a shard, X then Y speed */
int16_t stage14_shard_vy(unsigned arg);
int16_t stage14_shed_vx(unsigned arg);                  /* $BF20: two bytes a start argument: X speed then Y speed, each a whole pixel speed */
int16_t stage14_shed_vy(unsigned arg);


/* ---- the other tables of kinds $4A to $4D and the blocks: each a typed table, by an index in a byte ---- */
uint8_t stage14_dragon_facing(unsigned index);              /* $C308: its facing by the start argument */
uint8_t stage14_dragon_aim_spread(unsigned index);          /* $C3D0: added to the aim by a roll of 0 or 1 */
bool stage14_dragon_hit_allowed(unsigned index);            /* $BFD2: by state, whether a nearby strike turns it */
bool stage14_dragon_side_allowed(unsigned index);           /* $C058: by state, whether the player's side starts its attack */
uint8_t stage14_bat_heading(unsigned index);                /* $C4A0: kind $4C's heading by its slot less $12 */
uint8_t stage14_bat_turn(unsigned index);                   /* $C4A3: and added by its facing */
int8_t stage14_hold_target(unsigned index);                 /* $C59A: the X offset the player is held at, by the start argument (negated) */
int8_t stage14_hold_step(unsigned index);                   /* $C5A2: the step an offset takes toward it by the offset's sign bit */
bool stage14_brute_face_state(unsigned index);              /* $C5E8: by state, whether it faces the player every 8th frame */
uint8_t stage14_brute_count(unsigned index);                /* $C6C6: the count of its walk by its place 3's low two bits */
uint8_t stage14_brute_substate(unsigned index);             /* $C717: the substate it takes by its place 3's low three bits */
uint8_t stage14_block_height(unsigned index);               /* $CBD4: the Y low byte of what a block sheds, by its count over 8 */
uint8_t stage14_column_first(unsigned index);               /* $CDC5: the first row of the picture a column draws, by its place 0 */
uint8_t stage14_column_row(unsigned index);                 /* $CDC9: its row's first tile in the list by the row */
uint8_t stage14_column_tile_kind(unsigned index);          /* the terrain kind of the same tile */
uint8_t stage14_blank_entry_kind(void);                    /* the terrain kind of the blank tile $0110 */
uint8_t stage14_crystal_entry_kind(void);                  /* and of the crystal cells' tile $0111 */
uint8_t stage14_column_tile(unsigned index);                /* $CDD1: the tile list: four tiles a row */
int8_t stage14_lift_push_x(unsigned index);                 /* $CEEA: the high byte of the push along X by the start argument */
uint8_t stage14_lift_reach(unsigned index);                 /* $CEEC: the height of its block by the distance across */
uint8_t stage14_conveyor_reach(unsigned index);             /* $CF6B: the reach of kind $42 by its pick */
uint8_t stage14_delay_wait(unsigned index);                 /* $C943: the wait of kind $4F's fall by its start argument */
uint8_t stage14_chain_height(unsigned index);               /* $D5B0: the height added to a ring link's block by the X distance past 6 */
uint8_t stage14_lift_height(unsigned index);                /* $D17D: the height of its block by the distance across */

/* ---- and the word tables (a word at twice the index, in a byte): each a typed table ---- */
Stage14Point stage14_dragon_point(unsigned start_arg);  /* $C1C8: a point's X and Y in the level, a pair by the start argument */
int16_t stage14_dragon_toss_vx(unsigned start_arg);     /* $C362: the X speed it gives the player by the start argument */
int16_t stage14_brute_walk_vx(unsigned direction);      /* $C6A2: its walk's X speed by its direction */
int16_t stage14_brute_lunge_vx(unsigned facing);        /* $C789: by its facing */
int16_t stage14_brute_slide_vx(unsigned facing);        /* $C7A2: by its facing: the speed it slides at */
int16_t stage14_brute_slide_ease(unsigned facing);      /* $C7A6: by its facing: what it eases by */
MapPlace stage14_crystal_place(unsigned step);          /* $D02C: the map place of the pair of cells each step of kind $3F draws */
int16_t stage14_lift_vy(unsigned direction);            /* $CEB4: kind $45's Y speed by its direction (0 going up, 1 down) */
int16_t stage14_conveyor_push(unsigned side);           /* $CF6D: the push along X of kind $42 by its side (1 or 2: its place 0 over 2) */
int16_t stage14_lift_push(unsigned start_arg, bool far_half);   /* $D0EF: the push of kind $24 by its start argument and which half */

/* ---- tables read as records ---- */
Stage14BlockBox stage14_block_partner_box(unsigned frame_less_57);   /* $C8B5: four bytes a frame from $57: the box of kind $4E (a byte) */
Stage14Speed stage14_fall_offset(unsigned start_arg);   /* $C9A0: what kind $4F sheds: its X and Y speed (whole pixel speeds), by its start argument (two bytes, in a byte) */
uint8_t stage14_copy_frame(unsigned step);              /* $D33E: the frame of the copy of the player at animation step `step` (< STAGE14_COPY_STEPS) */
uint8_t stage14_copy_hold(unsigned step);               /* its frames to hold; 0 at the step after the last, where the list ends */

#endif
