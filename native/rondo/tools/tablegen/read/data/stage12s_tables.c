/*
 * stage12s_tables.c: the tables of stage 12's secret route's objects' overlay (stage12s_tables.h), at the addresses the original's
 * code read them at, in the objects' overlay.
 */
#include "data/data_internal.h"
#include "data/stage12s_tables.h"

static uint16_t word_of(const uint8_t *p)
{
    return (uint16_t)(p[0] | p[1] << 8);
}

#define SPEW_STEPS 0xAE96u              /* X then Y, a pair a direction */
#define SCATTER_STEP_X 0xB99Eu
#define SCATTER_VY 0xB9A0u              /* words */
#define SCATTER_LIST 0xB9BBu
#define GLOW_RASTER 0xC41Eu

uint8_t stage12s_spew_step_x(unsigned direction) { return overlay_bytes(SPEW_STEPS)[(direction & 7u) << 1]; }
uint8_t stage12s_spew_step_y(unsigned direction) { return overlay_bytes(SPEW_STEPS)[((direction & 7u) << 1) + 1u]; }
uint8_t stage12s_scatter_step_x(unsigned facing_left) { return overlay_bytes(SCATTER_STEP_X)[facing_left & 0xFFu]; }
int16_t stage12s_scatter_vy(unsigned pick) { return (int16_t)word_of(overlay_bytes(SCATTER_VY) + ((pick & 3u) << 1)); }
const uint8_t *stage12s_scatter_list(void) { return overlay_bytes(SCATTER_LIST); }
uint8_t stage12s_glow_raster(unsigned top_bit) { return overlay_bytes(GLOW_RASTER)[top_bit & 1u]; }

static const uint16_t boss_lists[S12B_LISTS] = {
    [S12B_LIST_ENTER] = 0xB455u, [S12B_LIST_WALK] = 0xB56Cu, [S12B_LIST_CROUCH] = 0xB5DCu, [S12B_LIST_LEAP] = 0xB63Au,
    [S12B_LIST_LAND] = 0xB667u, [S12B_LIST_HOP_CROUCH] = 0xB6A2u, [S12B_LIST_HOP] = 0xB6C5u, [S12B_LIST_HOP_LAND] = 0xB706u,
    [S12B_LIST_ROAR] = 0xB787u, [S12B_LIST_FALL] = 0xB85Fu, [S12B_LIST_BURN] = 0xB89Au, [S12B_LIST_RISE] = 0xB8C2u,
};

const uint8_t *stage12s_boss_list(Stage12sBossList list)
{
    return overlay_bytes(boss_lists[list]);
}

#define BOSS_WALK_VX 0xB579u            /* words */
#define BOSS_LEAP_VX 0xB5EBu
#define BOSS_HOP_VX 0xB6A7u
#define BOSS_ROAR_PICKS 0xB746u
#define BOSS_ROAR_SOUNDS 0xB7ACu
#define BOSS_PATTERNS 0xB91Eu           /* the pattern store's word address of each pattern */

int16_t stage12s_boss_walk_vx(unsigned direction) { return (int16_t)word_of(overlay_bytes(BOSS_WALK_VX) + (uint8_t)(direction << 1)); }
int16_t stage12s_boss_leap_vx(unsigned facing_left) { return (int16_t)word_of(overlay_bytes(BOSS_LEAP_VX) + (uint8_t)(facing_left << 1)); }
int16_t stage12s_boss_hop_vx(unsigned facing_left) { return (int16_t)word_of(overlay_bytes(BOSS_HOP_VX) + (uint8_t)(facing_left << 1)); }
uint8_t stage12s_boss_roar_pick(unsigned roars) { return overlay_bytes(BOSS_ROAR_PICKS)[roars & 7u]; }
uint8_t stage12s_boss_roar_sound(unsigned pick_less_one) { return overlay_bytes(BOSS_ROAR_SOUNDS)[pick_less_one & 0xFFu]; }

static const uint16_t twin_lists[S12T_LISTS] = {
    [S12T_LIST_RISE_A] = 0xBA94u, [S12T_LIST_FLOAT] = 0xBAF7u, [S12T_LIST_OPEN] = 0xBC4Du, [S12T_LIST_LUNGE] = 0xBCE9u,
    [S12T_LIST_CLOSE] = 0xBD2Bu, [S12T_LIST_DIVE] = 0xBE1Cu, [S12T_LIST_ORBIT] = 0xBF70u, [S12T_LIST_RISE_B] = 0xC17Eu,
};

const uint8_t *stage12s_twin_list(Stage12sTwinList list)
{
    return overlay_bytes(twin_lists[list]);
}

#define TWIN_DYING_LISTS 0xC0B1u        /* words: a list's address by the start argument */
#define TWIN_POINTS 0xBBBBu             /* four bytes a point: X then Y offsets, words */
#define TWIN_ATTACK_STEPS 0xBC1Eu
#define TWIN_DIVE_DX 0xBE18u            /* words */
#define TWIN_ORBIT_OFFSETS 0xBF6Eu

const uint8_t *stage12s_twin_dying_list(unsigned arg)
{
    return overlay_bytes(word_of(overlay_bytes(TWIN_DYING_LISTS) + (uint8_t)(arg << 1)));
}

int16_t stage12s_twin_point_dx(unsigned n) { return (int16_t)word_of(overlay_bytes(TWIN_POINTS) + (uint8_t)(n << 2)); }
int16_t stage12s_twin_point_dy(unsigned n) { return (int16_t)word_of(overlay_bytes(TWIN_POINTS) + (uint8_t)((n << 2) + 2u)); }
uint8_t stage12s_twin_attack_step(unsigned pick) { return overlay_bytes(TWIN_ATTACK_STEPS)[pick & 0xFFu]; }
int16_t stage12s_twin_dive_dx(unsigned top_bit) { return (int16_t)word_of(overlay_bytes(TWIN_DIVE_DX) + ((top_bit & 1u) << 1)); }
uint8_t stage12s_twin_orbit_offset(unsigned arg) { return overlay_bytes(TWIN_ORBIT_OFFSETS)[arg & 0xFFu]; }

TileWord stage12s_boss_pattern_word(unsigned pattern, unsigned word)
{
    uint16_t address = (uint16_t)(word_of(overlay_bytes((uint16_t)(BOSS_PATTERNS + (uint8_t)(pattern << 1)))) + word);

    return tile_word_of(address);
}
