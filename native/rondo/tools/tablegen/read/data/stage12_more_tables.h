/*
 * stage12_more_tables.h: the tables of stage 12's objects' overlay (sector 12D9) that kinds $23, $25, $27, $28, $2A, $2C, $2D, $2F,
 * $31, $34, $35 and $37 read, at the addresses the original's code read them at. A frame list is a pointer for object_step_frames.
 */
#ifndef RONDO_DATA_STAGE12_MORE_TABLES_H
#define RONDO_DATA_STAGE12_MORE_TABLES_H

#include <stdint.h>

#include "data/video_tables.h"

/* ---- kind $23, the arena's start: its two lists (WaitForScreen3_12DB's and CountThenFire12DB's, and HoldThenShoot12DB's) ---- */
const uint8_t *stage12_arena_hold_list(void);
const uint8_t *stage12_arena_shoot_list(void);

/* ---- kind $25, the thrower: the counts its throws are made at (by entry, 0 to 7) and the pair of whole speeds each gives ---- */
uint8_t stage12_toss_count(unsigned entry);
uint8_t stage12_toss_vx(unsigned entry);
uint8_t stage12_toss_vy(unsigned entry);

/* ---- kind $27, the rush: by the boss number ($2092, 0 to 5), the ADPCM to load (plus the character; 0 none), the kind started in
   slot $10 and the script started in slot 8 (0 none) ---- */
uint8_t stage12_rush_adpcm(unsigned boss);
uint8_t stage12_rush_kind(unsigned boss);
uint8_t stage12_rush_script(unsigned boss);

/* ---- kind $28, the first boss ---- */
const uint8_t *stage12_boss_flash_list(void);   /* states 1 and 2 and the death's fall */
const uint8_t *stage12_boss_spawn_list(void);   /* substate 2 */
const uint8_t *stage12_boss_box_list(void);     /* substate 4 */
const uint8_t *stage12_boss_move_list(void);    /* substates 5 to 8 */
const uint8_t *stage12_boss_end_list(void);     /* substate 9 */
uint8_t stage12_boss_flicker_mask(unsigned sixteenth);
uint16_t stage12_boss_point_x(unsigned pick);   /* one of four points it turns toward (0 to 3) */
uint16_t stage12_boss_point_y(unsigned pick);
uint8_t stage12_boss_rate(unsigned pick);       /* the rate its turn takes, picked at random (0 to 7) */
uint8_t stage12_boss_cycle(unsigned place);     /* the substates of its moves, in turn (0 to 7) */
uint8_t stage12_boss_throw_count(unsigned entry);       /* the counts its death throws on (0 to 7) */
uint8_t stage12_boss_throw_vx(unsigned entry);          /* and each one's whole speeds */
uint8_t stage12_boss_throw_vy(unsigned entry);

/* ---- kind $2A, the debris, by its number (its slot less $20, 0 to 11) ---- */
uint8_t stage12_debris_wait(unsigned number);
uint8_t stage12_debris_step_x(unsigned number); /* its first step's whole speeds */
uint8_t stage12_debris_step_y(unsigned number);
int16_t stage12_debris_vy(unsigned number);     /* the Y speed it flies from */
int16_t stage12_debris_step(unsigned number);   /* the X speed's change a flying frame */
uint8_t stage12_debris_lift(unsigned number);   /* the Y speed's fall (a byte) a flying frame */
const uint8_t *stage12_debris_list(void);

/* ---- kind $2C, the lead ---- */
const uint8_t *stage12_lead_walk_list(void);
int16_t stage12_lead_walk_speed(unsigned way);          /* the X speed of its walk, by its way (0 or 1) */
uint8_t stage12_lead_facing_angle(unsigned facing);     /* the angle it turns toward, by its facing */
uint8_t stage12_lead_cycle(unsigned place);             /* the substates of its turn's moves, in turn (0 to 7) */
const uint8_t *stage12_lead_spit_list(void);
const uint8_t *stage12_lead_bob_list(void);
uint8_t stage12_lead_launch(unsigned facing);           /* the byte both halves of its launch's X speed are, by its facing */
const uint8_t *stage12_lead_charge_list(void);
int16_t stage12_lead_charge_speed(unsigned facing);
const uint8_t *stage12_lead_fall_list(void);
uint8_t stage12_lead_script_count(unsigned entry);      /* the counts its death starts scripts at (0 to 3) */
/* The 64 words of the lead's pattern `pattern` (0 to 12), which its death dissolves. */
TileWord stage12_lead_pattern_word(unsigned pattern, unsigned word);

/* ---- kind $2D, the streamers, by their number (0 to 7) ---- */
uint8_t stage12_streamer_frame(unsigned number);
uint8_t stage12_streamer_lag(unsigned number);          /* where in the trail it reads */
/* The whole speed (X, then Y) of its follow of the lead: `table` 0 for state 1, 1 for state 2; `index` its number * 4 plus the lead's facing. */
uint8_t stage12_streamer_offset_x(unsigned table, unsigned index);
uint8_t stage12_streamer_offset_y(unsigned table, unsigned index);

/* ---- kind $2F, the spit ---- */
const uint8_t *stage12_spit_list(void);
uint8_t stage12_spit_step(unsigned facing);             /* its first step's X speed's high byte */
int16_t stage12_spit_speed(unsigned facing);
const uint8_t *stage12_spit_fly_list(void);

/* ---- kind $31, the walker with the arms ---- */
const uint8_t *stage12_walker1_arms_list(void);
const uint8_t *stage12_walker1_walk_list(unsigned state);       /* state 2's or state 3's */
int16_t stage12_walker1_walk_speed(unsigned way);
uint8_t stage12_walker1_cycle(unsigned place);
const uint8_t *stage12_walker1_roar_list(void);
const uint8_t *stage12_walker1_small_list(void);
const uint8_t *stage12_walker1_big_list(void);
const uint8_t *stage12_walker1_shoot_list(void);

/* ---- kind $34, the platforms, by their start argument (0 to 2) ---- */
uint16_t stage12_carrier_x(unsigned arg);               /* the place they load at (16 bits each) */
uint16_t stage12_carrier_y(unsigned arg);
int16_t stage12_carrier_vx(unsigned arg);               /* and the X speed they go at */

/* ---- kind $35, the spinning shots, by their start argument (0 to $0F) ---- */
uint8_t stage12_spinner_angle(unsigned arg);
uint8_t stage12_spinner_wait(unsigned arg);
uint16_t stage12_spinner_speed(unsigned arg);
/* The offset their turn (0 or 1) adds to the angle, which is also the angle a side of the player picks (0 for the player below, 1
   above). */
uint8_t stage12_spinner_turn(unsigned pick);
const uint8_t *stage12_spinner_list(unsigned pick);     /* the frame list by the angle's bits 4 to 6, halved (0 to 3) */

/* ---- kind $37, the walker with the shield ---- */
const uint8_t *stage12_walker2_walk_list(void);
int16_t stage12_walker2_walk_speed(unsigned way);
uint8_t stage12_walker2_cycle(unsigned place);
const uint8_t *stage12_walker2_chase_list(void);
const uint8_t *stage12_walker2_strike_list(void);
const uint8_t *stage12_walker2_leap_list(void);
const uint8_t *stage12_walker2_crash_list(void);
const uint8_t *stage12_walker2_quake_list(void);
const uint8_t *stage12_walker2_shoot_list(void);
const uint8_t *stage12_walker2_fall_list(void);
uint16_t stage12_walker2_level_y(unsigned pick);        /* the level's Y word by its count's low three bits */
uint8_t stage12_walker2_drip_place(unsigned place);     /* the X low bytes of its drops (0 to 15) */
/* The 64 words of the walker's pattern `pattern` (0 to 17), which its death dissolves. */
TileWord stage12_walker2_pattern_word(unsigned pattern, unsigned word);

#endif
