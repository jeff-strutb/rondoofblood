/*
 * stage14s_tables.h: the tables of stage 14's secret route's objects' overlay (sector 16C9) its own kinds read, at the addresses the
 * original's code read them at. A frame list is a pointer for object_step_frames; a reader says which routine reads it.
 */
#ifndef RONDO_STAGE14S_TABLES_H
#define RONDO_STAGE14S_TABLES_H

#include <stdint.h>

#include "data/video_tables.h"

/* @routine 16CB:14B CountHitsThenState16CB, the boss (kind $21): */
typedef enum Stage14sBossList {
    S14B_LIST_RISE,                     /* $B2A7 */
    S14B_LIST_FLOAT,                    /* $B36A */
    S14B_LIST_CRY,                      /* $B404 */
    S14B_LIST_FLY,                      /* $B530 */
    S14B_LISTS
} Stage14sBossList;
const uint8_t *stage14s_boss_list(Stage14sBossList list);
/* the counts its cry cues scripts at (0 to 4), and those scripts */
uint8_t stage14s_boss_cry_count(unsigned n);
uint8_t stage14s_boss_cry_script(unsigned n);
/* the points it flies to (0 to 7) */
uint16_t stage14s_boss_point_x(unsigned n);
uint16_t stage14s_boss_point_y(unsigned n);
/* the kind it calls by its calls made (0 to 3) */
uint8_t stage14s_boss_call_kind(unsigned n);
/* its recoil's X speed by its facing */
int16_t stage14s_boss_recoil_vx(unsigned facing_left);
/* its dissolve: word `word` (0 to 63) of pattern `pattern` (0 to 9) of its graphics */
#define STAGE14S_BOSS_PATTERN_WORDS 64u
TileWord stage14s_boss_pattern_word(unsigned pattern, unsigned word);

/* the other kinds' lists */
typedef enum Stage14sList {
    S14_LIST_SPIT,                      /* $B763 @routine 16CB:6EC */
    S14_LIST_SLIDE,                     /* $B7FD @routine 16CB:76A */
    S14_LIST_HEAD,                      /* $B901 @routine 16CC:06E */
    S14_LIST_HEAD_RISE,                 /* $B9EA */
    S14_LIST_SHARD,                     /* $BBD7 @routine 16CC:36D */
    S14_LIST_EYE_OPEN,                  /* $BC5C @routine 16CC:3F4 */
    S14_LIST_EYE,                       /* $BC9A */
    S14_LISTS
} Stage14sList;
const uint8_t *stage14s_list(Stage14sList list);
/* @routine 16CB:6EC LoadThenScatterAlongList: its speeds by random picks (0 to 3) */
int16_t stage14s_spit_vx(unsigned pick);
int16_t stage14s_spit_vy(unsigned pick);
/* @routine 16CC:112: the head's arm's first segment's Y step by the head's frame less $0C */
uint8_t stage14s_arm_step(unsigned frame_less_0c);
/* @routine 16CC:23C StateWhileOwner16CC: a segment's wait and frame by its slot less $11 (0 to 4) */
uint8_t stage14s_segment_wait(unsigned n);
uint8_t stage14s_segment_frame(unsigned n);
/* @routine 16CC:297 FollowSlot16ThenHold16CC: a hand's X step by its slot less $17 (0 or 1); a pull's easing by its sign */
uint8_t stage14s_hand_step(unsigned n);
uint8_t stage14s_pull_ease(unsigned negative);
/* @routine 16CC:4F5 LoadByArgTables16CC: a shard's frame and speeds by its start argument (0 to 5) */
uint8_t stage14s_shard_frame(unsigned arg);
int16_t stage14s_shard_vx(unsigned arg);
int16_t stage14s_shard_vy(unsigned arg);

#endif
