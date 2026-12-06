/*
 * stage12s_tables.h: the tables of stage 12's secret route's objects' overlay (sector 13F9) its own kinds read, at the addresses the
 * original's code read them at. A frame list is a pointer for object_step_frames; a reader says which routine reads it.
 */
#ifndef RONDO_STAGE12S_TABLES_H
#define RONDO_STAGE12S_TABLES_H

#include <stdint.h>

#include "data/video_tables.h"

/* @routine 13FA:636 SpewAndSettle13FA: its step's X and Y speeds' high bytes by its direction (0 to 7). */
uint8_t stage12s_spew_step_x(unsigned direction);
uint8_t stage12s_spew_step_y(unsigned direction);
/* @routine 13FC:14D LoadScatter13FC: its first step's X speed's high byte by slot $10's facing, its Y speed by a random pick, and
   its list. */
uint8_t stage12s_scatter_step_x(unsigned facing_left);
int16_t stage12s_scatter_vy(unsigned pick);
const uint8_t *stage12s_scatter_list(void);
/* @routine 13FD:3F2: the raster stage by its phase's top bit. */
uint8_t stage12s_glow_raster(unsigned top_bit);

/* @routine 13FB:2CA ChannelByFrameBoss13FB, the boss (kind $3C): */
typedef enum Stage12sBossList {
    S12B_LIST_ENTER,                    /* $B455 */
    S12B_LIST_WALK,                     /* $B56C */
    S12B_LIST_CROUCH,                   /* $B5DC */
    S12B_LIST_LEAP,                     /* $B63A */
    S12B_LIST_LAND,                     /* $B667 */
    S12B_LIST_HOP_CROUCH,               /* $B6A2 */
    S12B_LIST_HOP,                      /* $B6C5 */
    S12B_LIST_HOP_LAND,                 /* $B706 */
    S12B_LIST_ROAR,                     /* $B787 */
    S12B_LIST_FALL,                     /* $B85F */
    S12B_LIST_BURN,                     /* $B89A */
    S12B_LIST_RISE,                     /* $B8C2 */
    S12B_LISTS
} Stage12sBossList;
const uint8_t *stage12s_boss_list(Stage12sBossList list);
/* its walk's, its leap's and its hop's X speeds by its direction */
int16_t stage12s_boss_walk_vx(unsigned direction);
int16_t stage12s_boss_leap_vx(unsigned facing_left);
int16_t stage12s_boss_hop_vx(unsigned facing_left);
/* its roar's pick by its roars made (0 to 7), and the sound of a pick (1 to 3) */
uint8_t stage12s_boss_roar_pick(unsigned roars);
uint8_t stage12s_boss_roar_sound(unsigned pick_less_one);
/* its dissolve: word `word` (0 to 63) of pattern `pattern` (0 to 5) of its graphics */
#define STAGE12S_BOSS_PATTERN_WORDS 64u
TileWord stage12s_boss_pattern_word(unsigned pattern, unsigned word);

/* @routine 13FC:1C2 CheckedJump13FC1C2 and 13FD:11C CheckedJump13FD11C, the twins (kinds $3F and $40): */
typedef enum Stage12sTwinList {
    S12T_LIST_RISE_A,                   /* $BA94 */
    S12T_LIST_FLOAT,                    /* $BAF7 */
    S12T_LIST_OPEN,                     /* $BC4D */
    S12T_LIST_LUNGE,                    /* $BCE9 */
    S12T_LIST_CLOSE,                    /* $BD2B */
    S12T_LIST_DIVE,                     /* $BE1C */
    S12T_LIST_ORBIT,                    /* $BF70 */
    S12T_LIST_RISE_B,                   /* $C17E */
    S12T_LISTS
} Stage12sTwinList;
const uint8_t *stage12s_twin_list(Stage12sTwinList list);
/* its dying orbit's list by its start argument (0 to 3) */
const uint8_t *stage12s_twin_dying_list(unsigned arg);
/* the point about slot $10 it wanders to (0 to 8) */
int16_t stage12s_twin_point_dx(unsigned n);
int16_t stage12s_twin_point_dy(unsigned n);
/* its attack's first sub-step by its pick */
uint8_t stage12s_twin_attack_step(unsigned pick);
/* its dive's X offset from the player by its phase's top bit */
int16_t stage12s_twin_dive_dx(unsigned top_bit);
/* its orbit's angle offset by its start argument */
uint8_t stage12s_twin_orbit_offset(unsigned arg);

#endif
