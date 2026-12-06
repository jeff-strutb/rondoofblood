/*
 * stage10s_tables.h: the tables of stage 10's secret route's objects' overlay (sector 10C9) its own kinds read, held in
 * data/stage10s_data.h. A frame list is a FrameList for object_play_list; a reader says which routine reads it.
 */
#ifndef RONDO_STAGE10S_TABLES_H
#define RONDO_STAGE10S_TABLES_H

#include <stdint.h>

#include "data/frame_list.h"
#include "data/video_tables.h"

typedef enum Stage10sList {
    S10_LIST_DROP,                      /* $BE8C @routine 10CC:66C */
    S10_LIST_CHIP,                      /* $C008 @routine 10CC:7A4 */
    S10_LIST_BAT_WAKE,                  /* $C103 @routine 10CD:019 */
    S10_LIST_BAT_FLY,                   /* $C170 */
    S10_LIST_BAT_END,                   /* $C192 */
    S10_LIST_SPORE,                     /* $C1F8 @routine 10CD:1A1 */
    S10_LIST_SEEKER,                    /* $C314 @routine 10CD:23E */
    S10_LISTS
} Stage10sList;
FrameList stage10s_list(Stage10sList list);

typedef struct Stage10sBox {
    uint8_t dx, dy, half_w, half_h;
} Stage10sBox;

/* @routine 10CC:631 LoadAimByFacing10CC: its X speed by its facing. */
int16_t stage10s_hopper_vx(unsigned facing_left);
/* @routine 10CC:6AD ArmOfSlot10_10CC: the arm's hitbox by slot $10's frame less $A6 (0 to 7). */
Stage10sBox stage10s_arm_box(unsigned frame_less_a6);
/* @routine 10CC:7A4 LaunchByArg10CC: the first step's X speed's high byte by its facing; the angle's base by its direction. */
int16_t stage10s_chip_step_x(unsigned facing_left);        /* a whole speed: the original byte is its high byte */
uint8_t stage10s_chip_angle_base(unsigned direction);
/* @routine 10CD:019 JumpByStateTable10CD019: the angle's base by the player's side, the flight's length (arg 0, arg not 0) by a
   random pick, and its speeds by a random pick. */
uint8_t stage10s_bat_angle_base(unsigned side);
uint8_t stage10s_bat_count(unsigned pick);
uint8_t stage10s_bat_count_armed(unsigned pick);
uint16_t stage10s_bat_speed(unsigned pick);
/* @routine 10CD:1A1 LoadAimScattered10CD: its speed by a random pick. */
uint16_t stage10s_spore_speed(unsigned pick);
/* @routine 10CD:23E LoadArcBySlot10CD: by its slot less $13 (0 to 5) its first step's X and Y speeds' high bytes and its angle. */
int16_t stage10s_seeker_step_x(unsigned n);       /* whole speeds: the original bytes are their high bytes */
int16_t stage10s_seeker_step_y(unsigned n);
uint8_t stage10s_seeker_angle(unsigned n);
/* @routine 10CD:3F5 LoadAboveByWork10CD: by its pick (0 to 7) its list's number, its X offset from the player and its sway's turn. */
uint8_t stage10s_riser_list_number(unsigned pick);
int16_t stage10s_riser_dx(unsigned pick);
uint16_t stage10s_riser_turn(unsigned pick);
FrameList stage10s_riser_list(unsigned number);

/* @routine 10CB:17B PieceChannelByFrame10CB, the boss (kind $25): */
typedef enum Stage10sBossList {
    S10B_LIST_RISE,                     /* $B320 */
    S10B_LIST_ROAR,                     /* $B3D2 */
    S10B_LIST_LEAVE,                    /* $B4AA */
    S10B_LIST_FLY,                      /* $B580 */
    S10B_LIST_DIVE,                     /* $B64F */
    S10B_LIST_SINK,                     /* $B697 */
    S10B_LIST_COME_IN,                  /* $B728 */
    S10B_LIST_BREATHE,                  /* $B777 */
    S10B_LIST_SWING,                    /* $B7E6 */
    S10B_LIST_STRUCK,                   /* $B814 */
    S10B_LIST_LEAVE_AGAIN,              /* $B868 */
    S10B_LIST_WALK,                     /* $BA6A */
    S10B_LIST_LEAP,                     /* $BBBD */
    S10B_LIST_STOMP,                    /* $BC50 */
    S10B_LIST_CROUCH,                   /* $BC7C */
    S10B_LIST_SCREAM,                   /* $BCD6 */
    S10B_LIST_FALL,                     /* $BD97 */
    S10B_LISTS
} Stage10sBossList;
FrameList stage10s_boss_list(Stage10sBossList list);
/* the list number its frame cues on channel 5 (0 none), by its frame less 1 */
uint8_t stage10s_boss_cue(uint8_t frame_less_one);
/* the counts its rise and its roar cue scripts at (0 to $15, 0 to 7) */
uint8_t stage10s_boss_rise_cue(unsigned n);
uint8_t stage10s_boss_roar_cue(unsigned n);
/* its flight's target points (0 to 7) */
uint16_t stage10s_boss_target_x(unsigned n);
uint16_t stage10s_boss_target_y(unsigned n);
/* where it comes down, by bit 2 of the scroll's screen */
uint8_t stage10s_boss_landing_x(unsigned n);
/* its hitbox on the ground by its frame less $94 */
Stage10sBox stage10s_boss_box(uint8_t frame_less_94);
/* its walk's X speed, its leap's X speed (by its facing) and its stomp's X speed (by its side) */
int16_t stage10s_boss_walk_vx(unsigned facing_left);
int16_t stage10s_boss_leap_vx(unsigned facing_left);
int16_t stage10s_boss_stomp_vx(unsigned side);
/* its dissolve: word `word` (0 to 63) of pattern `pattern` (0 to 13) of its graphics */
#define STAGE10S_BOSS_PATTERN_WORDS 64u
TileWord stage10s_boss_pattern_word(unsigned pattern, unsigned word);

#endif
