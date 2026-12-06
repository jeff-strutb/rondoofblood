/*
 * stage2s_tables.h: the tables of stage 2's secret route's objects' overlay (sector 05C9) its own kinds read, held in
 * data/stage2s_data.h. A reader says which routine reads it. A frame list is a FrameList for object_play_list.
 */
#ifndef RONDO_STAGE2S_TABLES_H
#define RONDO_STAGE2S_TABLES_H

#include <stdbool.h>
#include <stdint.h>

#include "data/frame_list.h"
#include "data/video_tables.h"

typedef struct Stage2sSpeed {
    int16_t vx, vy;
} Stage2sSpeed;

/* @routine 05CC:294 FollowThenHomeIn: the X speed (whole pixels, 8.8) by the follower's place (0 to 3: its slot less $11, doubled, with
   the facing of slot $10). */
int16_t stage2s_follow_vx(unsigned place);
/* FollowThenHomeIn: what an aim byte gains a frame towards 0 (negative or not). */
uint8_t stage2s_aim_step(bool negative);
/* @routine 05CC:103 LoadRecordLaunchByFacing: the X speed at the launch (whole pixels, 8.8), and the X speed after it, by the facing. */
int16_t stage2s_bouncer_launch_vx(unsigned facing_left);
int16_t stage2s_bouncer_vx_after(unsigned facing_left);
/* @routine 05CC:134 StepListBounceOffFloorAtRandom: its frame list, and its X speed `pick` (0 to 15) and Y speed `pick` (0 to 7). */
FrameList stage2s_bouncer_list(void);
int16_t stage2s_bouncer_vx(unsigned pick);
int16_t stage2s_bouncer_vy(unsigned pick);
/* @routine 05CC:1B9 StepListFallThenLandOrClear and @routine 05CC:204 StepListThenClearWhenEnded: their frame lists. */
FrameList stage2s_bouncer_fall_list(void);
FrameList stage2s_bouncer_end_list(void);
/* @routine 05CB:0E3 LoadRecordThenRecordEventAtFifth: its frame list. */
FrameList stage2s_struck_list(void);
/* @routine 05CC:391 LoadRecordLaunchSideways: the X speed (whole pixels, 8.8) at the launch and after it, by the facing. */
int16_t stage2s_launch_vx(unsigned facing_left);
int16_t stage2s_launch_vx_after(unsigned facing_left);
/* @routine 05CC:3BA StepListFallThenTurnToPlayer: its frame list, and the X speed it takes by the side (the table's byte as both halves). */
FrameList stage2s_fall_list(void);
int16_t stage2s_turn_speed(unsigned side);
/* @routine 05CC:3FA StepListSpawnAndMoveXOrClear: its frame list. */
FrameList stage2s_run_list(void);
/* @routine 05CC:430 LoadRecordRandomFlingOrFall: the speed of fling `pick` (0 to 7). */
Stage2sSpeed stage2s_fling(unsigned pick);

/* ---- the boss, kind $24 (@routine 05CB:13F BossFrameRoutinesC and the code its tables name) ---- */

typedef enum Stage2sBossList {
    BOSS_LIST_ENTER,                    /* $B289 it comes on */
    BOSS_LIST_SWOOP,                    /* $B30B */
    BOSS_LIST_WALK,                     /* $B375 */
    BOSS_LIST_TURN,                     /* $B411 */
    BOSS_LIST_CROUCH,                   /* $B525 */
    BOSS_LIST_RISE,                     /* $B579 its jump while its Y speed is not negative */
    BOSS_LIST_DROP,                     /* $B580 and while it is */
    BOSS_LIST_SWEEP,                    /* $B62B */
    BOSS_LIST_THROW,                    /* $B675 */
    BOSS_LIST_SINK,                     /* $B74D */
    BOSS_LISTS
} Stage2sBossList;
FrameList stage2s_boss_list(Stage2sBossList list);
/* The list channel 5 list its frame plays (less $81), by its frame less 1; 0 none. */
uint8_t stage2s_boss_frame_list(uint8_t frame_less_one);
/* Its walk's X speed (the table's byte as both halves), by its facing. */
int16_t stage2s_boss_walk_speed(unsigned facing_left);
/* Its jump's X speed by its facing. */
int16_t stage2s_boss_jump_vx(unsigned facing_left);
/* The attack sub-step its count picks (0 to 7). */
uint8_t stage2s_boss_attack_pick(unsigned count);
/* As it sinks: the three counts its attribute changes at, and the attribute at each. */
#define STAGE2S_BOSS_ATTR_STEPS 3u
uint8_t stage2s_boss_attr_count(unsigned step);
uint8_t stage2s_boss_attr(unsigned step);
/* As it sinks: the eight frame counts it throws a piece at, and the piece's X and Y speeds (whole pixels, 8.8) at each. */
#define STAGE2S_BOSS_THROWS 8u
uint8_t stage2s_boss_throw_count(unsigned throw);
int16_t stage2s_boss_throw_vx(unsigned throw);
int16_t stage2s_boss_throw_vy(unsigned throw);
/* Its dissolve: word `word` (0 to 63) of pattern `pattern` (0 to 26) of its graphics. */
#define STAGE2S_BOSS_PATTERNS 27u
#define STAGE2S_BOSS_PATTERN_WORDS 64u
TileWord stage2s_boss_pattern_word(unsigned pattern, unsigned word);

#endif
