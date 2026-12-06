/*
 * stage8s_tables.h: the tables of stage 8's secret route's objects' overlay (sector 0E09) its own kinds read, held in
 * data/stage8s_data.h. A frame list is a FrameList for object_play_list; a reader says which routine reads it.
 */
#ifndef RONDO_STAGE8S_TABLES_H
#define RONDO_STAGE8S_TABLES_H

#include <stdint.h>

#include "data/frame_list.h"
#include "data/video_tables.h"

typedef enum Stage8sList {
    S8_LIST_FLY,                        /* $B972 */
    S8_LIST_AIM,                        /* $B9B7 */
    S8_LIST_SWOOP,                      /* $B9FA */
    S8_LIST_SPIN,                       /* $BAFC */
    S8_LIST_FADE,                       /* $BC91 @routine 0E0C:478 */
    S8_LIST_BURST,                      /* $BD2F @routine 0E0C:4A8 */
    S8_LIST_BAT,                        /* $BDB7 @routine 0E0C:587 */
    /* the boss's (kind $23, @routine 0E0B:040) */
    S8_LIST_BOSS_RISE,                  /* $B1BA */
    S8_LIST_BOSS_ROAR,                  /* $B25C */
    S8_LIST_BOSS_WALK_ON,               /* $B2DE state 4 */
    S8_LIST_BOSS_WALK_BACK,             /* $B2ED state 5 */
    S8_LIST_BOSS_LUNGE,                 /* $B463 */
    S8_LIST_BOSS_CROUCH,                /* $B4BC */
    S8_LIST_BOSS_AIR,                   /* $B50F */
    S8_LIST_BOSS_LAND,                  /* $B53C */
    S8_LIST_BOSS_THROW,                 /* $B568 */
    S8_LIST_BOSS_SUMMON,                /* $B5D2 */
    S8_LIST_BOSS_SUMMON_END,            /* $B5FE */
    S8_LIST_BOSS_QUAKE,                 /* $B640 */
    S8_LIST_BOSS_FALL,                  /* $B75A */
    S8_LISTS
} Stage8sList;
FrameList stage8s_list(Stage8sList list);

typedef struct Stage8sSpeed {
    int16_t vx, vy;
} Stage8sSpeed;

typedef struct Stage8sHitbox {
    uint8_t dx, dy, half_w, half_h;
} Stage8sHitbox;

/* @routine 0E0C:045 LoadThenSwingAndDrop: its first step's and its swing's X speed's high byte by its facing, and its Y (screen and
   pixel) by its swings. */
int16_t stage8s_swing_step(unsigned facing_left);   /* X speeds, 8.8 */
int16_t stage8s_swing_vx(unsigned facing_left);
uint16_t stage8s_swing_y(unsigned swings);
/* @routine 0E0C:381 LoadRandomFall0E0C: its frame and size (pick 0 to 3), its X speed (pick 0 to 15). */
uint8_t stage8s_rain_frame(unsigned pick);
uint8_t stage8s_rain_size(unsigned pick);
int16_t stage8s_rain_vx(unsigned pick);
/* @routine 0E0C:412 CopyPlaceAndHitBoxOfSlot10: the boss's hitbox by its frame less 1 (its half width 8 less than it is kept). */
Stage8sHitbox stage8s_boss_box(uint8_t frame_less_one);
/* @routine 0E0C:587: the bat's angle by its start argument. */
uint8_t stage8s_bat_angle(unsigned arg);
/* @routine 0E0C:5C0: a shard's first step (X and Y speeds' high bytes) and speeds by its start argument, and its bounces' Y speeds. */
int16_t stage8s_shard_step_x(unsigned arg);   /* speeds, 8.8 */
int16_t stage8s_shard_step_y(unsigned arg);
Stage8sSpeed stage8s_shard_speed(unsigned arg);
int16_t stage8s_shard_bounce(unsigned bounces);

/* @routine 0E0B:040 CheckedJump0E0B040, the boss (kind $23): */
/* whether it turns to the player every 8 frames in state `state` */
uint8_t stage8s_boss_faces_in(unsigned state);
/* its own hitbox by its frame less 1 (the offset doubled in a byte, then added twice) */
Stage8sHitbox stage8s_boss_own_box(uint8_t frame_less_one);
/* its walk: the X speed by its direction (0 right, 1 left), the state a wall sends it to by the state less 4 */
int16_t stage8s_boss_walk_vx(unsigned direction);
uint8_t stage8s_boss_walk_turn(unsigned state_less_4);
/* the walks before its next attack, by its attacks made (0 to 3) */
uint8_t stage8s_boss_walk_wait(unsigned attacks);
/* the attack by (its health halved, high nibble) + its attacks made (low nibble): 0 none; then the attack's first sub-step */
uint8_t stage8s_boss_attack_pick(unsigned index);
uint8_t stage8s_boss_attack_step(unsigned pick);
/* the lunge's X speed's high byte by its facing */
int16_t stage8s_boss_lunge_vx(unsigned facing_left);   /* an X speed, 8.8 */
/* the leap's speeds by the player's X distance's top three bits */
Stage8sSpeed stage8s_boss_leap(unsigned distance_eighth);
/* the throw: the hold counts (0 to 2) its frame throws at */
uint8_t stage8s_boss_throw_count(unsigned n);
/* the quake: a drop's X by its drops made (0 to 15), the level's Y word by its frames (0 to 7) */
uint8_t stage8s_boss_drop_x(unsigned drops);
uint16_t stage8s_boss_quake_y(unsigned frames);
/* its dissolve: word `word` (0 to 63) of pattern `pattern` (0 to 17) of its graphics */
#define STAGE8S_BOSS_PATTERNS 18u
#define STAGE8S_BOSS_PATTERN_WORDS 64u
TileWord stage8s_boss_pattern_word(unsigned pattern, unsigned word);

#endif
