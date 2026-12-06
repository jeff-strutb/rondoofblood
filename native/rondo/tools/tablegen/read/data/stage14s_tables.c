/*
 * stage14s_tables.c: the tables of stage 14's secret route's objects' overlay (stage14s_tables.h), at the addresses the original's
 * code read them at, in the objects' overlay.
 */
#include "data/data_internal.h"
#include "data/stage14s_tables.h"

static uint16_t word_of(const uint8_t *p)
{
    return (uint16_t)(p[0] | p[1] << 8);
}

static const uint16_t boss_lists[S14B_LISTS] = {
    [S14B_LIST_RISE] = 0xB2A7u, [S14B_LIST_FLOAT] = 0xB36Au, [S14B_LIST_CRY] = 0xB404u, [S14B_LIST_FLY] = 0xB530u,
};

const uint8_t *stage14s_boss_list(Stage14sBossList list)
{
    return overlay_bytes(boss_lists[list]);
}

#define BOSS_CRY_COUNTS 0xB42Du
#define BOSS_CRY_SCRIPTS 0xB432u
#define BOSS_POINTS 0xB510u             /* four bytes a point: X then Y, words */
#define BOSS_CALL_KINDS 0xB56Bu
#define BOSS_RECOIL_VX 0xB619u          /* words */
#define BOSS_PATTERNS 0xB6D8u           /* the pattern store's word address of each pattern */

uint8_t stage14s_boss_cry_count(unsigned n) { return overlay_bytes(BOSS_CRY_COUNTS)[n]; }
uint8_t stage14s_boss_cry_script(unsigned n) { return overlay_bytes(BOSS_CRY_SCRIPTS)[n]; }
uint16_t stage14s_boss_point_x(unsigned n) { return word_of(overlay_bytes(BOSS_POINTS) + (uint8_t)(n << 2)); }
uint16_t stage14s_boss_point_y(unsigned n) { return word_of(overlay_bytes(BOSS_POINTS) + (uint8_t)((n << 2) + 2u)); }
uint8_t stage14s_boss_call_kind(unsigned n) { return overlay_bytes(BOSS_CALL_KINDS)[n & 0xFFu]; }
int16_t stage14s_boss_recoil_vx(unsigned facing_left) { return (int16_t)word_of(overlay_bytes(BOSS_RECOIL_VX) + (uint8_t)(facing_left << 1)); }

static const uint16_t lists[S14_LISTS] = {
    [S14_LIST_SPIT] = 0xB763u, [S14_LIST_SLIDE] = 0xB7FDu, [S14_LIST_HEAD] = 0xB901u, [S14_LIST_HEAD_RISE] = 0xB9EAu,
    [S14_LIST_SHARD] = 0xBBD7u, [S14_LIST_EYE_OPEN] = 0xBC5Cu, [S14_LIST_EYE] = 0xBC9Au,
};

const uint8_t *stage14s_list(Stage14sList list)
{
    return overlay_bytes(lists[list]);
}

#define SPIT_VX 0xB73Fu                 /* words */
#define SPIT_VY 0xB747u
#define ARM_STEPS 0xB95Bu
#define SEGMENT_WAITS 0xBA73u
#define SEGMENT_FRAMES 0xBA78u
#define HAND_STEPS 0xBB69u
#define PULL_EASE 0xBB6Bu
#define SHARD_FRAMES 0xBD2Au
#define SHARD_SPEEDS 0xBD30u            /* four bytes: X then Y speed, words */

int16_t stage14s_spit_vx(unsigned pick) { return (int16_t)word_of(overlay_bytes(SPIT_VX) + ((pick & 3u) << 1)); }
int16_t stage14s_spit_vy(unsigned pick) { return (int16_t)word_of(overlay_bytes(SPIT_VY) + ((pick & 3u) << 1)); }
uint8_t stage14s_arm_step(unsigned frame_less_0c) { return overlay_bytes(ARM_STEPS)[frame_less_0c & 0xFFu]; }
uint8_t stage14s_segment_wait(unsigned n) { return overlay_bytes(SEGMENT_WAITS)[n & 0xFFu]; }
uint8_t stage14s_segment_frame(unsigned n) { return overlay_bytes(SEGMENT_FRAMES)[n & 0xFFu]; }
uint8_t stage14s_hand_step(unsigned n) { return overlay_bytes(HAND_STEPS)[n & 0xFFu]; }
uint8_t stage14s_pull_ease(unsigned negative) { return overlay_bytes(PULL_EASE)[negative & 1u]; }
uint8_t stage14s_shard_frame(unsigned arg) { return overlay_bytes(SHARD_FRAMES)[arg & 0xFFu]; }
int16_t stage14s_shard_vx(unsigned arg) { return (int16_t)word_of(overlay_bytes(SHARD_SPEEDS) + (uint8_t)(arg << 2)); }
int16_t stage14s_shard_vy(unsigned arg) { return (int16_t)word_of(overlay_bytes(SHARD_SPEEDS) + (uint8_t)((arg << 2) + 2u)); }

TileWord stage14s_boss_pattern_word(unsigned pattern, unsigned word)
{
    uint16_t address = (uint16_t)(word_of(overlay_bytes((uint16_t)(BOSS_PATTERNS + (uint8_t)(pattern << 1)))) + word);

    return tile_word_of(address);
}
