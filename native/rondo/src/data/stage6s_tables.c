/*
 * stage6s_tables.c: the tables of stage 6's secret route's objects' overlay (stage6s_tables.h), at the addresses the original's
 * code read them at, in the objects' overlay.
 */
#include "data/data_internal.h"
#include "data/stage6s_tables.h"

static uint16_t word_of(const uint8_t *p)
{
    return (uint16_t)(p[0] | p[1] << 8);
}

static const uint16_t lists[S6_LISTS] = {
    [S6_LIST_GATE_OPEN] = 0xAF8Au, [S6_LIST_FLAME] = 0xBF4Cu, [S6_LIST_FALLING_BLOCK] = 0xC0F6u,
};

const uint8_t *stage6s_list(Stage6sList list)
{
    return overlay_bytes(lists[list]);
}

#define SCATTERS 0xABE8u                /* eight bytes a piece: index, X and Y speeds' high bytes, then X and Y speeds high first */
#define SHAKES 0xAD6Bu                  /* four words */
#define COLUMN_SHAKES 0xC087u
#define WALL_CRACKS 0xAE02u             /* the Y offset, then the frame, a pair by the cracks */
#define WALL_PIECE_VX_HIGH 0xAE4Eu
#define FLAME_VX_HIGH 0xBF4Au
#define FLAME_SIZES 0xBF51u             /* half width, then half height, a pair by the frame less 1 */
#define LEAP_VX_HIGH 0xBF9Bu
#define LEAP_SPEEDS 0xBF9Du             /* four bytes a leaper: X speed, then Y speed, low bytes first */
#define FOLLOWER_HITBOXES 0xC33Bu
#define COLUMN_FRAMES 0xC085u
#define BLOCK_WAITS 0xC0C0u
#define DISSOLVE_PATTERNS 0xC1AFu       /* seven addresses */
#define FLOOR_MAP 0x0F00u               /* the burnt floor's row of the map, its place byte the low byte */

Stage6sScatter stage6s_scatter(unsigned n)
{
    const uint8_t *r = overlay_bytes(SCATTERS) + (uint8_t)(n << 3);
    Stage6sScatter s = { r[0], r[1], r[2], (int16_t)(r[3] << 8 | r[4]), (int16_t)(r[5] << 8 | r[6]) };

    return s;
}

uint16_t stage6s_shake(unsigned phase)
{
    return word_of(overlay_bytes(SHAKES) + ((phase & 3u) << 1));
}

uint16_t stage6s_column_shake(unsigned phase)
{
    return word_of(overlay_bytes(COLUMN_SHAKES) + ((phase & 3u) << 1));
}

uint8_t stage6s_wall_dy(unsigned cracks)
{
    return overlay_bytes(WALL_CRACKS)[(uint8_t)(cracks << 1)];
}

uint8_t stage6s_wall_frame(unsigned cracks)
{
    return overlay_bytes(WALL_CRACKS)[(uint8_t)((cracks << 1) + 1u)];
}

uint8_t stage6s_wall_piece_vx_high(unsigned side)
{
    return overlay_bytes(WALL_PIECE_VX_HIGH)[side & 1u];
}

uint8_t stage6s_flame_vx_high(unsigned facing_left)
{
    return overlay_bytes(FLAME_VX_HIGH)[facing_left & 0xFFu];
}

uint8_t stage6s_flame_half_w(uint8_t frame_less_one)
{
    return overlay_bytes(FLAME_SIZES)[(uint8_t)(frame_less_one << 1)];
}

uint8_t stage6s_flame_half_h(uint8_t frame_less_one)
{
    return overlay_bytes(FLAME_SIZES)[(uint8_t)((frame_less_one << 1) + 1u)];
}

uint8_t stage6s_leap_vx_high(unsigned facing_left)
{
    return overlay_bytes(LEAP_VX_HIGH)[facing_left & 0xFFu];
}

Stage6sSpeed stage6s_leap_speed(unsigned n)
{
    const uint8_t *r = overlay_bytes(LEAP_SPEEDS) + (uint8_t)(n << 2);
    Stage6sSpeed s = { (int16_t)word_of(r), (int16_t)word_of(r + 2) };

    return s;
}

Stage6sHitbox stage6s_follower_hitbox(uint8_t frame_less_one)
{
    const uint8_t *r = overlay_bytes(FOLLOWER_HITBOXES) + (uint8_t)(frame_less_one << 2);
    Stage6sHitbox box = { r[0], r[1], r[2], r[3] };

    return box;
}

uint8_t stage6s_column_frame(unsigned bit)
{
    return overlay_bytes(COLUMN_FRAMES)[bit & 1u];
}

uint8_t stage6s_block_wait(unsigned arg)
{
    return overlay_bytes(BLOCK_WAITS)[arg & 0xFFu];
}

/* @routine 0B4D:19E (the pattern table at $C1AF; 0B4D:1BD steps the address as a whole word) */
TileWord stage6s_dissolve_word(unsigned pattern, unsigned word)
{
    return tile_word_of((uint16_t)(word_of(overlay_bytes((uint16_t)(DISSOLVE_PATTERNS + 2u * pattern))) + word));
}

MapPlace stage6s_floor_place(uint8_t place)
{
    return map_place_of(FLOOR_MAP | place, SCREEN_MAP_COLUMNS);
}

/* ---- the boss ---- */

static const uint16_t boss_lists[S6B_LISTS] = {
    [S6B_LIST_WALK] = 0xB7F8u, [S6B_LIST_PICK] = 0xB8D2u, [S6B_LIST_CROUCH] = 0xB936u, [S6B_LIST_LEAP] = 0xB97Du,
    [S6B_LIST_BREATHE] = 0xB9D5u, [S6B_LIST_CHARGE] = 0xBA3Cu, [S6B_LIST_STOMP_RIGHT] = 0xBAA9u,
    [S6B_LIST_STOMP_LEFT] = 0xBAB2u, [S6B_LIST_STOMP_FALL] = 0xBAFDu, [S6B_LIST_SLAM] = 0xBB1Fu, [S6B_LIST_JAB] = 0xBC00u,
    [S6B_LIST_SWIPE] = 0xBC22u, [S6B_LIST_STRUCK] = 0xBC9Bu, [S6B_LIST_STRUCK_END] = 0xBCC3u, [S6B_LIST_DYING] = 0xBD57u,
    [S6B_LIST_STAGGER] = 0xBDB2u, [S6B_LIST_TOPPLE] = 0xBE1Au, [S6B_LIST_COLLAPSE] = 0xBE76u,
};

#define BOSS_FACES 0xB596u
#define BOSS_DAMAGE_ROWS 0xB5D2u
#define BOSS_STAGGERS 0xB5E2u
#define BOSS_HITBOXES 0xC207u           /* four bytes by the frame less 1 */
#define BOSS_WAKE_STEPS 0xB729u         /* four bytes a step: frame, script, wait */
#define BOSS_WALK_VX_HIGH 0xB805u
#define BOSS_WALK_LENGTHS 0xB830u
#define BOSS_MOVE_STATES 0xB89Du
#define BOSS_MOVE_PICKS 0xB8A2u         /* rows of sixteen */
#define BOSS_LEAPS 0xB93Fu              /* four bytes a step: X speed, then Y speed */
#define BOSS_CHARGE_STEP 0xBA38u
#define BOSS_CHARGE_RUN 0xBA3Au
#define BOSS_STOMP_HOP 0xBABBu
#define BOSS_JAB_STEP 0xBC07u
#define BOSS_STRUCK_VX 0xBC6Bu          /* a word by the facing */
#define BOSS_STAGGER_VX_HIGH 0xBDB7u
#define BOSS_TOPPLE_VX_HIGH 0xBDB9u
#define BOSS_BOUNCES 0xBE83u            /* three words */
#define BOSS_THROW_COUNTS 0xBEC3u
#define BOSS_THROW_SPEEDS 0xBED3u       /* X then Y speed's high byte */
#define BOSS_COLLAPSE_SCRIPTS 0xBF09u
#define SLAM_MAP 0x0600u                /* the floor's row of the map */

const uint8_t *stage6s_boss_list(Stage6sBossList list)
{
    return overlay_bytes(boss_lists[list]);
}

uint8_t stage6s_boss_faces(uint8_t state)
{
    return overlay_bytes(BOSS_FACES)[state];
}

uint8_t stage6s_boss_damage_row(uint8_t state)
{
    return overlay_bytes(BOSS_DAMAGE_ROWS)[state];
}

uint8_t stage6s_boss_staggers(uint8_t state)
{
    return overlay_bytes(BOSS_STAGGERS)[state];
}

Stage6sHitbox stage6s_boss_hitbox(uint8_t frame_less_one)
{
    const uint8_t *r = overlay_bytes(BOSS_HITBOXES) + (uint8_t)(frame_less_one << 2);
    Stage6sHitbox box = { r[0], r[1], r[2], r[3] };

    return box;
}

uint8_t stage6s_boss_wake_frame(unsigned step)
{
    return overlay_bytes(BOSS_WAKE_STEPS)[(uint8_t)(step << 2)];
}

uint8_t stage6s_boss_wake_script(unsigned step)
{
    return overlay_bytes(BOSS_WAKE_STEPS)[(uint8_t)((step << 2) + 1u)];
}

uint8_t stage6s_boss_wake_wait(unsigned step)
{
    return overlay_bytes(BOSS_WAKE_STEPS)[(uint8_t)((step << 2) + 2u)];
}

uint8_t stage6s_boss_walk_vx_high(unsigned direction)
{
    return overlay_bytes(BOSS_WALK_VX_HIGH)[direction & 0xFFu];
}

uint8_t stage6s_boss_walk_length(unsigned count)
{
    return overlay_bytes(BOSS_WALK_LENGTHS)[count & 3u];
}

uint8_t stage6s_boss_move_pick(uint8_t row_and_random)
{
    return overlay_bytes(BOSS_MOVE_PICKS)[row_and_random];
}

uint8_t stage6s_boss_move_state(unsigned pick)
{
    return overlay_bytes(BOSS_MOVE_STATES)[pick & 0xFFu];
}

Stage6sSpeed stage6s_boss_leap(unsigned distance_step)
{
    const uint8_t *r = overlay_bytes(BOSS_LEAPS) + (uint8_t)(distance_step << 2);
    Stage6sSpeed s = { (int16_t)word_of(r), (int16_t)word_of(r + 2) };

    return s;
}

uint8_t stage6s_boss_charge_step(unsigned facing_left)
{
    return overlay_bytes(BOSS_CHARGE_STEP)[facing_left & 0xFFu];
}

uint8_t stage6s_boss_charge_run(unsigned facing_left)
{
    return overlay_bytes(BOSS_CHARGE_RUN)[facing_left & 0xFFu];
}

uint8_t stage6s_boss_stomp_hop(unsigned facing_left)
{
    return overlay_bytes(BOSS_STOMP_HOP)[facing_left & 0xFFu];
}

uint8_t stage6s_boss_jab_step(unsigned facing_left)
{
    return overlay_bytes(BOSS_JAB_STEP)[facing_left & 0xFFu];
}

int16_t stage6s_boss_struck_vx(unsigned facing_left)
{
    return (int16_t)word_of(overlay_bytes(BOSS_STRUCK_VX) + (uint8_t)(facing_left << 1));
}

uint8_t stage6s_boss_stagger_vx_high(unsigned facing_left)
{
    return overlay_bytes(BOSS_STAGGER_VX_HIGH)[facing_left & 0xFFu];
}

uint8_t stage6s_boss_topple_vx_high(unsigned facing_left)
{
    return overlay_bytes(BOSS_TOPPLE_VX_HIGH)[facing_left & 0xFFu];
}

int16_t stage6s_boss_bounce_vy(unsigned count)
{
    return (int16_t)word_of(overlay_bytes(BOSS_BOUNCES) + (uint8_t)(count << 1));
}

uint8_t stage6s_boss_throw_count(unsigned n)
{
    return overlay_bytes(BOSS_THROW_COUNTS)[n];
}

uint8_t stage6s_boss_throw_vx_high(unsigned n)
{
    return overlay_bytes(BOSS_THROW_SPEEDS)[n << 1];
}

uint8_t stage6s_boss_throw_vy_high(unsigned n)
{
    return overlay_bytes(BOSS_THROW_SPEEDS)[(n << 1) + 1u];
}

uint8_t stage6s_boss_collapse_script(unsigned n)
{
    return overlay_bytes(BOSS_COLLAPSE_SCRIPTS)[n];
}

MapPlace stage6s_slam_place(uint8_t column)
{
    return map_place_of(SLAM_MAP | column, SCREEN_MAP_COLUMNS);
}
