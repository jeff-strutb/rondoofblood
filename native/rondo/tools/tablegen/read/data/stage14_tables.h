/*
 * stage14_tables.h: the tables of zStage 14's objects' overlay (sector 1619), read where the original's code read them.
 */
#ifndef RONDO_DATA_STAGE14_TABLES_H
#define RONDO_DATA_STAGE14_TABLES_H

#include <stdint.h>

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
const uint8_t *stage14_list(Stage14List which);
const uint8_t *stage14_lift_list(unsigned arg);          /* $D0F7: kind $24's list by its start argument */

/* ---- the kinds from $2B to $34 ---- */
uint16_t stage14_point_x(unsigned point);       /* $B49E: the eight points the flier heads for, X then Y, a word each */
uint16_t stage14_point_y(unsigned point);
uint8_t stage14_scatter_step(unsigned facing);          /* $B58D */
uint8_t stage14_scatter_angle(unsigned facing);         /* $B58F */
uint8_t stage14_scatter_heading(unsigned facing);       /* $B591 */
int16_t stage14_piece_vx(unsigned pick);                /* $B773: four bytes a piece, the X speed then the Y speed (words) */
int16_t stage14_piece_vy(unsigned pick);


/* ---- the kinds from $35 to $37 (the crawler, its leaping brother and what it breaks into) ---- */
const uint8_t *stage14_face_list(unsigned index);       /* $B831: the lists of FaceAndAnimate by its Y (0, 2, 4 or 6), a pointer each */
uint8_t stage14_drift_speed(unsigned side);             /* $B81A: its X speed's high byte by the side of the player (0 or 1) */
uint8_t stage14_throw_wait(unsigned count);             /* $B930: the wait after a throw by its count's low two bits */
uint8_t stage14_leap_across_speed(unsigned index);      /* $B97B: its leap's X speed's high byte */
typedef struct Stage14Fragment {                        /* $B9E9: eight bytes a piece of the crawler that breaks */
    uint8_t wait, frames;
    int16_t vx, vy;
} Stage14Fragment;
Stage14Fragment stage14_fragment(unsigned piece);
int16_t stage14_leap_vx(unsigned pick);                 /* $BA54: the X speed by the distance over 32 (words) */
const uint8_t *stage14_toss_list(unsigned index);       /* $BABC: a pointer each */

/* ---- kind $47, the big walker, and what it makes ---- */
uint8_t stage14_pace_speed(unsigned facing);            /* $BBFE: its X speed's high byte by its facing */
uint8_t stage14_walk_speed(unsigned side);              /* $BC5F: and while it steps toward or away */
const uint8_t *stage14_walk_list(unsigned index);       /* $BC61: the lists of its steps, by the state less 4, a pointer each */
uint8_t stage14_walker_sound(unsigned pick);            /* $BB18: the sound of its hit by its place 7 */
uint8_t stage14_walker_health(unsigned pick);           /* $BB8B: its health by the start argument's high nibble */
typedef struct Stage14Row { uint8_t first, end; } Stage14Row;
Stage14Row stage14_row(unsigned pick);                  /* $BDEE: the start arguments of the pieces it starts (first, one past last) */
typedef struct Stage14Box { uint8_t dx, dy; } Stage14Box;
Stage14Box stage14_partner_box(unsigned frame_less_10); /* $BF6F: its partner's box offset by the frame $10 to $16 */
uint8_t stage14_hop_step(unsigned facing);              /* $BE2C */
int16_t stage14_hop_vx(unsigned pick);                  /* $BE2E: words */
int16_t stage14_shard_vx(unsigned arg);                 /* $BEB0: four bytes a shard, X then Y speed */
int16_t stage14_shard_vy(unsigned arg);
uint8_t stage14_shed_vx_high(unsigned arg);             /* $BF20: two bytes: X speed's high byte, Y's */
uint8_t stage14_shed_vy_high(unsigned arg);


/* ---- the other tables of kinds $4A to $4D, read byte by byte (stage14_byte) or word by word (stage14_word, a word's low byte first) ---- */
typedef enum Stage14Table {
    S14_T_DRAGON_POINTS,                /* $C1C8: words: a point's X and Y in the level, a pair by the start argument */
    S14_T_DRAGON_FACING,                /* $C308: its facing by the start argument */
    S14_T_DRAGON_TOSS_VX,               /* $C362: words: the X speed it gives the player by the start argument */
    S14_T_DRAGON_AIM_SPREAD,            /* $C3D0: added to the aim by a roll of 0 or 1 */
    S14_T_DRAGON_HIT_ALLOWED,           /* $BFD2: by state, whether a nearby strike turns it */
    S14_T_DRAGON_SIDE_ALLOWED,          /* $C058: by state, whether the player's side starts its attack */
    S14_T_BAT_HEADINGS,                 /* $C4A0: kind $4C's heading by its slot less $12 */
    S14_T_BAT_TURNS,                    /* $C4A3: and added by its facing */
    S14_T_HOLD_TARGETS,                 /* $C59A: the X offset the player is held at, by the start argument (negated) */
    S14_T_HOLD_STEPS,                   /* $C5A2: the step an offset takes toward it by the offset's sign bit */
    S14_T_BRUTE_FACE_STATES,            /* $C5E8: by state, whether it faces the player every 8th frame */
    S14_T_BRUTE_COUNTS,                 /* $C6C6: the count of its walk by its place 3's low two bits */
    S14_T_BRUTE_WALK_VX,                /* $C6A2: words: its walk's X speed by its direction */
    S14_T_BRUTE_SUBSTATES,              /* $C717: the substate it takes by its place 3's low three bits */
    S14_T_BRUTE_LUNGE_VX,               /* $C789: words by its facing */
    S14_T_BRUTE_SLIDE_VX,               /* $C7A2: words by its facing: the speed it slides at */
    S14_T_BRUTE_SLIDE_EASE,             /* $C7A6: words by its facing: what it eases by */
    S14_T_BLOCK_HEIGHTS,                /* $CBD4: the Y low byte of what a block sheds, by its count over 8 */
    S14_T_COLUMN_FIRST,                 /* $CDC5: the first row of the picture a column draws, by its place 0 */
    S14_T_COLUMN_ROWS,                  /* $CDC9: its row's first tile in the list by the row */
    S14_T_COLUMN_TILES,                 /* $CDD1: the tile list: four tiles a row */
    S14_T_CRYSTAL_ADDRESSES,            /* $D02C: words: the map word address of the pair of cells each step of kind $3F draws */
    S14_T_PARTNER_BOXES,                /* $C8B5: four bytes a frame from $57: the box offset and half sizes of kind $4E */
    S14_T_LIFT_VY,                      /* $CEB4: words: kind $45's Y speed by its direction (0 or 2, a byte offset) */
    S14_T_LIFT_PUSH_X,                  /* $CEEA: the high byte of the push along X by the start argument */
    S14_T_LIFT_REACH,                   /* $CEEC: the height of its block by the distance across */
    S14_T_CONVEYOR_REACH,               /* $CF6B: the reach of kind $42 by its pick */
    S14_T_CONVEYOR_PUSH,                /* $CF6D: the push along X, a word from the byte offset 2 or 4 */
    S14_T_DELAY_WAITS,                  /* $C943: the wait of kind $4F's fall by its start argument */
    S14_T_FALL_OFFSETS,                 /* $C9A0: the X and Y speed of what kind $4F sheds, by its start argument */
    S14_T_COPY_STEPS,                   /* $D33E: pairs: frames to hold, then the frame of the copy of the player (a hold of 0 ends) */
    S14_T_CHAIN_HEIGHTS,                /* $D5B0: the height added to a ring link's block by the X distance past 6 */
    S14_T_LIFT_PUSHES,                  /* $D0EF: words: the push of kind $24 by its start argument and which half */
    S14_T_LIFT_HEIGHTS,                 /* $D17D: the height of its block by the distance across */
    S14_T_LIFT_LISTS,                   /* $D0F7: pointers to its lists by its start argument */
    S14_TABLES
} Stage14Table;
uint8_t stage14_byte(Stage14Table table, unsigned index);
uint16_t stage14_word(Stage14Table table, unsigned index);

#endif
