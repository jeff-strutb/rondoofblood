/*
 * stage7s_tables.c: the tables of stage 7's secret route's objects' overlay (stage7s_tables.h), at the addresses the original's
 * code read them at, in the objects' overlay.
 */
#include "data/data_internal.h"
#include "data/stage7s_tables.h"

static uint16_t word_of(const uint8_t *p)
{
    return (uint16_t)(p[0] | p[1] << 8);
}

static const uint16_t lists[S7_LISTS] = {
    [S7_LIST_BLOCK] = 0xB187u, [S7_LIST_SHARD] = 0xBC6Fu, [S7_LIST_BOUNCER] = 0xBD51u, [S7_LIST_SPARK] = 0xC0A3u,
    [S7_LIST_CAGE_SHAKE] = 0xC196u, [S7_LIST_CAGE_ROLL] = 0xC191u,
};

const uint8_t *stage7s_list(Stage7sList list)
{
    return overlay_bytes(lists[list]);
}

#define SOUNDED_LISTS 0xBB2Du           /* an address a number */
#define DRIFTER_LISTS 0xBBACu
#define RING_LISTS 0xBF66u
#define ORBIT_LISTS 0xC02Au

static const uint8_t *list_at(uint16_t table, unsigned n)
{
    return overlay_bytes(word_of(overlay_bytes(table) + (uint8_t)(n << 1)));
}

const uint8_t *stage7s_sounded_list(unsigned n) { return list_at(SOUNDED_LISTS, n); }
const uint8_t *stage7s_drifter_list(unsigned n) { return list_at(DRIFTER_LISTS, n); }
const uint8_t *stage7s_ring_list(unsigned arg) { return list_at(RING_LISTS, arg); }
const uint8_t *stage7s_orbit_list(unsigned n) { return list_at(ORBIT_LISTS, n); }

#define BLOCK_WAITS 0xB15Du
#define EYE_SHOWS 0xBAAFu               /* by the boss's frame */
#define SOUNDED_VX_HIGH 0xBB10u
#define SOUNDED_SOUNDS 0xBB12u
#define DRIFTER_VX_HIGH 0xBB89u
#define DRIFTER_SPEEDS 0xBB8Bu          /* four bytes a number: X speed, then Y speed */
#define SHARD_STEPS 0xBC1Cu             /* eight words */
#define SHARD_VX 0xBC2Cu
#define SHARD_VY 0xBC3Cu
#define BOUNCER_VX_HIGH 0xBCD1u
#define BOUNCER_SPEEDS 0xBCD3u          /* eight words */
#define BOUNCER_ANGLES 0xBCE3u
#define BOUNCER_HALF_H 0xBD78u
#define HUNTER_TURNS 0xBDE1u
#define RING_ANGLES 0xBEF2u
#define ORBIT_ANGLES 0xC005u
#define CAGE_ITEMS 0xC160u
#define WATCH_MAP 0x05FBu               /* the map entry it watches */

uint8_t stage7s_block_wait(unsigned arg) { return overlay_bytes(BLOCK_WAITS)[arg & 0xFFu]; }
uint8_t stage7s_eye_shows(uint8_t boss_frame) { return overlay_bytes(EYE_SHOWS)[boss_frame]; }
uint8_t stage7s_sounded_vx_high(unsigned facing_left) { return overlay_bytes(SOUNDED_VX_HIGH)[facing_left & 0xFFu]; }
uint8_t stage7s_sounded_sound(unsigned n) { return overlay_bytes(SOUNDED_SOUNDS)[n & 0xFFu]; }
uint8_t stage7s_drifter_vx_high(unsigned facing_left) { return overlay_bytes(DRIFTER_VX_HIGH)[facing_left & 0xFFu]; }

Stage7sSpeed stage7s_drifter_speed(unsigned n)
{
    const uint8_t *r = overlay_bytes(DRIFTER_SPEEDS) + (uint8_t)(n << 2);
    Stage7sSpeed s = { (int16_t)word_of(r), (int16_t)word_of(r + 2) };

    return s;
}

int16_t stage7s_shard_step(unsigned pick) { return (int16_t)word_of(overlay_bytes(SHARD_STEPS) + ((pick & 7u) << 1)); }
int16_t stage7s_shard_vx(unsigned pick) { return (int16_t)word_of(overlay_bytes(SHARD_VX) + ((pick & 7u) << 1)); }
int16_t stage7s_shard_vy(unsigned pick) { return (int16_t)word_of(overlay_bytes(SHARD_VY) + ((pick & 7u) << 1)); }
uint8_t stage7s_bouncer_vx_high(unsigned facing_left) { return overlay_bytes(BOUNCER_VX_HIGH)[facing_left & 0xFFu]; }
uint16_t stage7s_bouncer_speed(unsigned pick) { return word_of(overlay_bytes(BOUNCER_SPEEDS) + ((pick & 7u) << 1)); }
uint8_t stage7s_bouncer_angle(unsigned arg) { return overlay_bytes(BOUNCER_ANGLES)[arg & 0xFFu]; }
uint8_t stage7s_bouncer_half_h(unsigned frame_less_17) { return overlay_bytes(BOUNCER_HALF_H)[frame_less_17 & 0xFFu]; }
uint8_t stage7s_hunter_turn(unsigned pick) { return overlay_bytes(HUNTER_TURNS)[pick & 3u]; }
uint8_t stage7s_ring_angle(unsigned arg) { return overlay_bytes(RING_ANGLES)[arg & 0xFFu]; }
uint8_t stage7s_orbit_angle(unsigned n) { return overlay_bytes(ORBIT_ANGLES)[n & 0xFFu]; }
uint8_t stage7s_cage_item(unsigned stock) { return overlay_bytes(CAGE_ITEMS)[stock]; }

MapPlace stage7s_watch_place(void)
{
    return map_place_of(WATCH_MAP, SCREEN_MAP_COLUMNS);
}

/* ---- the boss ---- */

static const uint16_t boss_lists[S7B_LISTS] = {
    [S7B_LIST_RISE] = 0xB3E0u, [S7B_LIST_SUMMON] = 0xB582u, [S7B_LIST_VANISH] = 0xB5E6u, [S7B_LIST_APPEAR] = 0xB65Bu,
    [S7B_LIST_TURN_RIGHT] = 0xB793u, [S7B_LIST_TURN_LEFT] = 0xB79Eu, [S7B_LIST_PLAYER_DOWN] = 0xB7C4u,
    [S7B_LIST_RECOIL] = 0xB829u, [S7B_LIST_DEATH] = 0xB86Au, [S7B_LIST_DEATH_FLOAT] = 0xB8ABu,
    [S7B_LIST_DEATH_GLOW] = 0xB989u, [S7B_LIST_DEATH_FALL] = 0xBA0Du,
};

#define BOSS_FRAME_LISTS 0xB1B3u        /* by the frame */
#define BOSS_HITBOX_PICKS 0xB292u       /* by the frame less 1: 0 none, else the box less 1 */
#define BOSS_HITBOXES 0xBA2Eu           /* four bytes a box */
#define BOSS_DRIFT_WAITS 0xB406u
#define BOSS_DRIFT_SPEEDS 0xB44Fu       /* four words */
#define BOSS_DRIFT_SLOWS 0xB4A0u        /* eight bytes */
#define BOSS_DRIFT_PAUSES 0xB4A8u
#define BOSS_ATTACKS 0xB52Cu            /* rows of sixteen */
#define BOSS_APPEAR_PLACES 0xB623u
#define BOSS_ORBIT_ANGLES 0xB939u
#define BOSS_ORBIT_SOUNDS 0xB941u

const uint8_t *stage7s_boss_list(Stage7sBossList list)
{
    return overlay_bytes(boss_lists[list]);
}

uint8_t stage7s_boss_frame_list(uint8_t frame)
{
    return overlay_bytes(BOSS_FRAME_LISTS)[frame];
}

bool stage7s_boss_hitbox(uint8_t frame_less_one, Stage7sHitbox *box)
{
    uint8_t pick = overlay_bytes(BOSS_HITBOX_PICKS)[frame_less_one];
    const uint8_t *r;

    if (pick == 0)
        return false;
    r = overlay_bytes(BOSS_HITBOXES) + (uint8_t)((pick - 1u) << 2);
    box->dx = r[0];
    box->dy = r[1];
    box->half_w = r[2];
    box->half_h = r[3];
    return true;
}

uint8_t stage7s_boss_drift_wait(unsigned pick) { return overlay_bytes(BOSS_DRIFT_WAITS)[pick & 3u]; }
uint16_t stage7s_boss_drift_speed(unsigned count) { return word_of(overlay_bytes(BOSS_DRIFT_SPEEDS) + ((count & 3u) << 1)); }
uint8_t stage7s_boss_drift_slow(unsigned count) { return overlay_bytes(BOSS_DRIFT_SLOWS)[count & 7u]; }
uint8_t stage7s_boss_drift_pause(unsigned pick) { return overlay_bytes(BOSS_DRIFT_PAUSES)[pick & 3u]; }
uint8_t stage7s_boss_attack(uint8_t row_and_count) { return overlay_bytes(BOSS_ATTACKS)[row_and_count]; }
uint8_t stage7s_boss_appear_place(unsigned pick) { return overlay_bytes(BOSS_APPEAR_PLACES)[pick & 7u]; }
uint8_t stage7s_boss_orbit_angle(unsigned n) { return overlay_bytes(BOSS_ORBIT_ANGLES)[n]; }
uint8_t stage7s_boss_orbit_sound(unsigned n) { return overlay_bytes(BOSS_ORBIT_SOUNDS)[n & 3u]; }
