/*
 * stage11_more_tables.h: the tables of stage 11's objects' overlay (sector 1179) that the kinds of object/stage11_more*.c,
 * stage11_flyer.c and stage11_bank4.c read, and the tables of the stage's bank four (its code at $8000 to $9FFF, which the leaper and
 * the thrower run in), held in data/stage11_data.h (written by tools/tablegen from the disc). A reader says which routine reads it and
 * gives the table's entry typed: a list as a FrameList (the animation list a kind steps: pairs of a hold and a frame, ended by a hold
 * of 0), a hitbox as a Stage11Box, a pair of speeds as a Stage11Speed. Where the original indexed in a byte, the reader takes its
 * index in a byte as the original did (a word table by twice the index, in a byte: 128 entries).
 */
#ifndef RONDO_DATA_STAGE11_MORE_TABLES_H
#define RONDO_DATA_STAGE11_MORE_TABLES_H

#include <stdint.h>

#include "data/frame_list.h"
#include "data/stage11_tables.h"

/* The leaper's start: its X speed and its X pixel place. */
typedef struct Stage11LeaperStart {
    int16_t vx;
    uint16_t x;
} Stage11LeaperStart;
/* The leap's acceleration: the step its X speed takes and the speed it stops at. */
typedef struct Stage11Accel {
    int16_t step;
    uint16_t target;
} Stage11Accel;
/* A piece the walker shatters into: its picture and life (its first two own bytes), its X and Y speeds. */
typedef struct Stage11WalkerPiece {
    uint8_t picture, life;
    int16_t vx, vy;
} Stage11WalkerPiece;
/* One of the guard's walks: the list it steps and its X speed. */
typedef struct Stage11GuardWalk {
    FrameList list;
    int16_t vx;
} Stage11GuardWalk;

/* ---- kind $25, the flyer (the overlay) ---- */
uint8_t stage11_flyer_wait(unsigned pick);                      /* its weaving count at its start, by two random bits */
/* Where it starts along X: three rows of eight words (the scroll moving left, still, moving right), by the word (three random bits). */
uint16_t stage11_flyer_edge_x(unsigned row, unsigned pick);
uint8_t stage11_flyer_edge_y(unsigned pick);                    /* and its Y low byte, by two random bits */
uint16_t stage11_flyer_weave_wait(unsigned pick);               /* what it waits after its dive: eight words, by three random bits */
FrameList stage11_flyer_weave_list(void);
FrameList stage11_flyer_rise_list(void);
FrameList stage11_flyer_walk_list(void);                        /* turning and walking */
int16_t stage11_flyer_walk_speed(unsigned facing);              /* its walking X speed by facing */
uint8_t stage11_flyer_choice(unsigned pick);                    /* what it does next, by the high nibble of a random byte: 0 state 6, 1 state 4, 2 the hop */
int16_t stage11_flyer_facing_speed(unsigned facing);            /* its X speed by facing, after a hop */
FrameList stage11_flyer_spit_list(void);
int16_t stage11_flyer_bounce_speed(unsigned bounces);           /* its Y speed for each of its two bounces (0 or 1) */
int16_t stage11_flyer_slide_step(unsigned facing);              /* its X speed's step by facing while it slides */
FrameList stage11_flyer_fall_list(void);                        /* its last list, flashing as it falls (the leaper's, too) */

/* ---- kinds $26 and $28 (the stage's bank four) ---- */
uint8_t stage11_thrower_piece(unsigned count);                  /* the kind a piece of the thrower's is, by the low three bits of its count */
uint8_t stage11_thrower_wait(unsigned which);                   /* the least wait of its throw by its start argument less 2 (0 or 1: the throws are its start arguments 2 and 3) */
Stage11LeaperStart stage11_leaper_start(unsigned angle);        /* the leaper's start, by the low bit of its angle */
uint8_t stage11_leaper_y(unsigned pick);                        /* its Y low byte by two random bits */
FrameList stage11_leaper_list(void);
Stage11Speed stage11_leaper_leap(unsigned pick);                /* its eight leaps by three random bits */

/* ---- kind $29, the carrier ---- */
uint16_t stage11_carrier_range(unsigned arg);                   /* the count of its first leg by its start argument (a word, doubled in a byte) */
uint16_t stage11_carrier_pace(unsigned arg);                    /* the count of each of its legs by its start argument */
uint16_t stage11_carrier_target(unsigned direction);            /* the X speed it reaches by its direction */
int16_t stage11_carrier_step(unsigned direction);               /* and the step it takes toward it */

/* ---- kind $3A: its list by the side the player touched it from (0 or 1) ---- */
FrameList stage11_touch_list(unsigned side);

/* ---- kind $32, the leap ---- */
int16_t stage11_leap_speed(unsigned kind);                      /* its X speed by the kind of its leap (0 and 1) */
int16_t stage11_leap_reach(unsigned reach);                     /* its X speed by the player's distance over 32 (0 to 7; the kind 2 leap) */
Stage11Speed stage11_leap_step(unsigned kind);                  /* its first step's speeds (X, Y) by the kind of its leap: whole speeds, the original's bytes are their high bytes */
FrameList stage11_leap_list(void);
Stage11Accel stage11_leap_accel(unsigned row);                  /* its acceleration by its second kind: a row is four bytes, indexed in a byte: 64 rows */

/* ---- kinds $33 and $35 ---- */
int16_t stage11_held_speed(unsigned facing);                    /* kind $33: its X speed's high byte by the facing of the object after it */
int16_t stage11_arm_speed(unsigned facing);                     /* kind $35: its X speed by facing */

/* ---- kind $38: its frame list ---- */
FrameList stage11_wave_list(void);

/* ---- kind $3C: the wait of each of the six pieces it bursts into (0 to 5), and its list while it homes ---- */
uint8_t stage11_piece_wait(unsigned piece);
FrameList stage11_home_list(void);

/* ---- kind $3E ---- */
uint8_t stage11_segment_frame(unsigned number);                 /* the frame a segment takes by its number */
uint16_t stage11_segment_rate(unsigned rate);                   /* its orbit's phase step by the low two bits of its rate */

/* ---- kind $2B, the walker ---- */
uint8_t stage11_walker_faces(unsigned state);                   /* whether it turns to the player, by its state */
FrameList stage11_walker_list(unsigned which);                  /* its walking lists (forward 0, back 1) */
int16_t stage11_walker_speed(unsigned side);                    /* its walking X speed's high byte by its side */
int16_t stage11_walker_hop_speed(unsigned facing);              /* its hop's X speed's high byte by its facing */
uint8_t stage11_walker_count(unsigned cycle);                   /* the wait of each of its next steps, by the low two bits of its cycle */
int16_t stage11_walker_step_speed(unsigned side);               /* its step's X speed's high byte by its side */
FrameList stage11_walker_step_list(void);
int16_t stage11_walker_leap(unsigned reach);                    /* its leap's X speed by the player's distance over 32 (0 to 7) */
FrameList stage11_walker_crouch_list(void);
FrameList stage11_walker_land_list(void);
int16_t stage11_walker_side_speed(unsigned side);               /* its launch's X speed by the player's side (0 or 1) */
Stage11WalkerPiece stage11_walker_piece(unsigned piece);        /* the eight pieces it shatters into (0 to 7) */
/* Its hit box by its frame less $29 in a byte: the row the first table gives by it, then that row's box (four bytes a row, in a byte). */
Stage11Box stage11_walker_box(unsigned frame_row);

/* ---- kind $2F, the guard ---- */
uint8_t stage11_guard_faces(unsigned state);                    /* whether it turns to the player, by its state */
Stage11GuardWalk stage11_guard_walk(unsigned kind);             /* its walks by the kind of walk, 0 to 3 */
uint8_t stage11_guard_next_state(unsigned picks);               /* the state it takes next: the pick its count's low three bits give, and the state that pick is */
uint8_t stage11_guard_wait(unsigned sum);                       /* the wait before its next pick, by two bits of the player's distance sum */
int16_t stage11_guard_lunge(unsigned facing);                   /* its lunge's X speed high byte by facing */
FrameList stage11_guard_lunge_list(void);
uint8_t stage11_guard_stomp_wait(unsigned sum);                 /* the wait after its stomp by two bits of the player's distance sum */
FrameList stage11_guard_stomp_list(unsigned above);             /* its stomp's list by whether the player is above (0 or 1) */
FrameList stage11_guard_pace_list(void);
/* Its strike's X speed (rows of two words) by the frame less $0C (0 or 1) and the facing: the word at four bytes a frame and two a facing, in a byte. */
int16_t stage11_guard_strike_speed(unsigned along, unsigned facing);
FrameList stage11_guard_strike_list(void);
FrameList stage11_guard_shed_list(void);
#define STAGE11_SHED_COUNTS 8u
uint8_t stage11_guard_shed_count(unsigned entry);               /* the eight counts it sheds a piece at (0 to 7) */
Stage11Speed stage11_guard_shed_speed(unsigned entry);           /* and each piece's speeds' high bytes (X, Y) */

/* ---- kind $31, the keeper ---- */
uint8_t stage11_keeper_faces(unsigned state);                   /* whether it turns to the player, by its state */
/* Where it holds the object before it, by its frame less $42 in a byte (pairs of speeds' high bytes: X, Y; doubled in a byte, so 128). */
Stage11Speed stage11_keeper_hold_offset(unsigned frame_row);
int16_t stage11_keeper_walk_speed(unsigned side);               /* its walking X speed by side */
FrameList stage11_keeper_walk_list(void);
uint8_t stage11_keeper_wait(unsigned pattern);                  /* its waits by its pattern step (the low three bits) */
uint8_t stage11_keeper_cycle(unsigned at);                      /* its next substate by its start argument times 16 plus its pattern step, in a byte */
FrameList stage11_keeper_cast_list(unsigned cast);              /* its three casts' lists (0 to 2) */
FrameList stage11_keeper_step_list(void);
int16_t stage11_keeper_step_speed(unsigned facing);             /* its X speed by facing */
int16_t stage11_keeper_hop(unsigned hops);                      /* its hops' Y speeds */
FrameList stage11_keeper_rise_list(void);
uint8_t stage11_keeper_throw_count(unsigned entry);             /* the eight counts it throws a piece at (0 to 7) */
Stage11Speed stage11_keeper_throw_speed(unsigned entry);         /* and each piece's speeds' high bytes (X, Y) */

/* ---- kind $34, the boss ---- */
uint8_t stage11_boss_faces(unsigned state);                     /* whether it turns to the player, by its state */
/* Its hit box by its frame less 2 in a byte: the row the first table gives by it, then that row's box (its half width less 8). */
Stage11Box stage11_boss_box(unsigned frame_row);
/* Where it holds the object before it, by its frame less 2 in a byte (pairs of speeds' high bytes: X, Y; doubled in a byte, so 128). */
Stage11Speed stage11_boss_hold_offset(unsigned frame_row);
uint8_t stage11_boss_cycle(unsigned cycle);                     /* the substate of its next move, by the low three bits of its cycle */
int16_t stage11_boss_dash_speed(unsigned heading);              /* its X speed's high byte by its heading while it looks ahead and dashes */
FrameList stage11_boss_walk_list(void);                         /* its walking list (the dash's, too) */
FrameList stage11_boss_charge_list(void);
int16_t stage11_boss_charge_speed(unsigned facing);
FrameList stage11_boss_run_list(void);
int16_t stage11_boss_run_speed(unsigned facing);
int16_t stage11_boss_ram_speed(unsigned facing);
FrameList stage11_boss_ram_list(void);
FrameList stage11_boss_throw_list(void);
uint8_t stage11_boss_wait(unsigned rounds);                     /* the count of its next look by the low two bits of the rounds it has made */
FrameList stage11_boss_shed_list(void);
uint8_t stage11_boss_shed_count(unsigned entry);                /* the eight counts it sheds a piece at (0 to 7) */
Stage11Speed stage11_boss_shed_speed(unsigned entry);            /* and each piece's speeds' high bytes (X, Y) */

#endif
