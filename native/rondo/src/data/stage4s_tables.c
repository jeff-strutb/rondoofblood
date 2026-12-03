/*
 * stage4s_tables.c: the tables of stage 4's secret route's objects' overlay (stage4s_tables.h), at the addresses the original's
 * code read them at, in the objects' overlay.
 */
#include "data/data_internal.h"
#include "data/stage4s_tables.h"

#define FALLER_LIST 0xAB72u
#define WAKER_LIST 0xAC31u
#define WAKER_LIST_BEATEN 0xACAEu
#define WAKER_FALL_LIST 0xACB2u
#define SHARD_VX 0xAD21u                /* a word a shard */
#define SHARD_WAITS 0xAD29u
#define ECHO_LAGS 0xB736u
#define ECHO_LAGS_SHADOW 0xB73Au
#define ECHO_LISTS 0xB73Eu              /* an address an echo */
#define BOSS_HITBOXES 0xB8F7u           /* four bytes a frame: X and Y offsets, half width and height */
#define FOLLOWER_HITBOXES 0xB9DFu
#define BOBBERS 0xB82Fu                 /* two bytes a bobber: X speed's high byte, wait */
#define THROWN_SPEEDS 0xB8A8u           /* four bytes a piece: X speed, then Y speed, low bytes first */
#define THROWN_LIST 0xB8E8u

static uint16_t word_of(const uint8_t *p)
{
    return (uint16_t)(p[0] | p[1] << 8);
}

static Stage4sHitbox hitbox_at(uint16_t table, uint8_t frame_less_one)
{
    const uint8_t *r = overlay_bytes(table) + (uint8_t)(frame_less_one << 2);
    Stage4sHitbox box = { r[0], r[1], r[2], r[3] };

    return box;
}

const uint8_t *stage4s_faller_list(void)
{
    return overlay_bytes(FALLER_LIST);
}

const uint8_t *stage4s_waker_list(bool beaten)
{
    return overlay_bytes(beaten ? WAKER_LIST_BEATEN : WAKER_LIST);
}

const uint8_t *stage4s_waker_fall_list(void)
{
    return overlay_bytes(WAKER_FALL_LIST);
}

int16_t stage4s_shard_vx(unsigned n)
{
    return (int16_t)word_of(overlay_bytes(SHARD_VX) + (uint8_t)(n << 1));
}

uint8_t stage4s_shard_wait(unsigned n)
{
    return overlay_bytes(SHARD_WAITS)[n & 0xFFu];
}

uint8_t stage4s_echo_lag(unsigned n)
{
    return overlay_bytes(ECHO_LAGS)[n & 0xFFu];
}

uint8_t stage4s_echo_lag_shadow(unsigned n)
{
    return overlay_bytes(ECHO_LAGS_SHADOW)[n & 0xFFu];
}

const uint8_t *stage4s_echo_list(unsigned n)
{
    return overlay_bytes(word_of(overlay_bytes(ECHO_LISTS) + (uint8_t)(n << 1)));
}

Stage4sHitbox stage4s_boss_hitbox(uint8_t frame_less_one)
{
    return hitbox_at(BOSS_HITBOXES, frame_less_one);
}

Stage4sHitbox stage4s_follower_hitbox(uint8_t frame_less_one)
{
    return hitbox_at(FOLLOWER_HITBOXES, frame_less_one);
}

uint8_t stage4s_bobber_vx_high(unsigned n)
{
    return overlay_bytes(BOBBERS)[(uint8_t)(n << 1)];
}

uint8_t stage4s_bobber_wait(unsigned n)
{
    return overlay_bytes(BOBBERS)[(uint8_t)((n << 1) + 1u)];
}

Stage4sSpeed stage4s_thrown_speed(unsigned n)
{
    const uint8_t *r = overlay_bytes(THROWN_SPEEDS) + (uint8_t)(n << 2);
    Stage4sSpeed speed = { (int16_t)word_of(r), (int16_t)word_of(r + 2) };

    return speed;
}

const uint8_t *stage4s_thrown_list(void)
{
    return overlay_bytes(THROWN_LIST);
}

/* ---- the boss ---- */

#define BOSS_LISTS 0xAF72u              /* an address an index */
#define BOSS_FACES_PLAYER 0xADC0u       /* by its state */
#define BOSS_STUNNABLE 0xADF8u          /* by its state */
#define BOSS_HELPER_KINDS 0xAEDAu       /* five bytes */
#define BOSS_WALK_VX_HIGH 0xAF63u       /* by its direction */
#define BOSS_MOVE_STATES 0xAFDAu        /* eight bytes */
#define BOSS_MOVE_WAITS 0xAFE2u         /* four bytes */
#define BOSS_MOVE_PICKS 0xAFE6u         /* rows of sixteen */
#define BOSS_FLIGHTS 0xB109u            /* four bytes a flight: X speed, then Y speed, low bytes first */
#define BOSS_BOUNCE_PICKS 0xB20Du       /* sixteen bytes */
#define BOSS_RETURN_VX_HIGH 0xB259u     /* by its X's top bit */
#define BOSS_SWOOP_SPEEDS 0xB2A7u       /* four words */
#define BOSS_DASH_VX 0xB3B5u            /* a word by the facing */
#define BOSS_DASH_SLOW 0xB3EEu          /* a word by the facing */
#define BOSS_STRUCK_VX 0xB5B5u          /* a word by the player's side */
#define BOSS_ERASE_TABLES 0xBD0Bu       /* address words; a table is sixteen bytes on from the first by the step's bit 7 */

const uint8_t *stage4s_boss_list(unsigned index)
{
    return overlay_bytes(word_of(overlay_bytes(BOSS_LISTS) + (uint8_t)(index << 1)));
}

bool stage4s_boss_faces_player(uint8_t state)
{
    return overlay_bytes(BOSS_FACES_PLAYER)[state] != 0;
}

bool stage4s_boss_stunnable(uint8_t state)
{
    return overlay_bytes(BOSS_STUNNABLE)[state] != 0;
}

uint8_t stage4s_boss_helper_kind(unsigned n)
{
    return overlay_bytes(BOSS_HELPER_KINDS)[n];
}

uint8_t stage4s_boss_walk_vx_high(unsigned direction)
{
    return overlay_bytes(BOSS_WALK_VX_HIGH)[direction & 0xFFu];
}

uint8_t stage4s_boss_move_wait(unsigned count)
{
    return overlay_bytes(BOSS_MOVE_WAITS)[count & 0x03u];
}

uint8_t stage4s_boss_move_pick(uint8_t row_and_random)
{
    return overlay_bytes(BOSS_MOVE_PICKS)[row_and_random];
}

uint8_t stage4s_boss_move_state(unsigned pick)
{
    return overlay_bytes(BOSS_MOVE_STATES)[pick & 0xFFu];
}

Stage4sSpeed stage4s_boss_flight(unsigned pick)
{
    const uint8_t *r = overlay_bytes(BOSS_FLIGHTS) + ((pick & 7u) << 2);
    Stage4sSpeed speed = { (int16_t)word_of(r), (int16_t)word_of(r + 2) };

    return speed;
}

uint8_t stage4s_boss_bounce_pick(unsigned random)
{
    return overlay_bytes(BOSS_BOUNCE_PICKS)[random & 0x0Fu];
}

uint8_t stage4s_boss_return_vx_high(unsigned left_half)
{
    return overlay_bytes(BOSS_RETURN_VX_HIGH)[left_half & 1u];
}

uint16_t stage4s_boss_swoop_speed(unsigned pick)
{
    return word_of(overlay_bytes(BOSS_SWOOP_SPEEDS) + ((pick & 3u) << 1));
}

int16_t stage4s_boss_dash_vx(unsigned facing_left)
{
    return (int16_t)word_of(overlay_bytes(BOSS_DASH_VX) + ((facing_left & 1u) << 1));
}

int16_t stage4s_boss_dash_slow(unsigned facing_left)
{
    return (int16_t)word_of(overlay_bytes(BOSS_DASH_SLOW) + ((facing_left & 1u) << 1));
}

int16_t stage4s_boss_struck_vx(unsigned side)
{
    return (int16_t)word_of(overlay_bytes(BOSS_STRUCK_VX) + ((side & 1u) << 1));
}

/* @routine 088C:472 (BC72) and 088C:4B0: entry `entry` (a byte offset, 0 to 31) of table `table` (0 or 1), the word `word` on from its
   address, the low byte stepped alone (the original added to its low byte without the carry). */
TileWord stage4s_boss_erase_word(unsigned table, unsigned entry, unsigned word, bool *present)
{
    const uint8_t *r = overlay_bytes((uint16_t)(BOSS_ERASE_TABLES + (table ? 0x10u : 0u) + entry));
    uint8_t low = (uint8_t)(r[0] + word);

    *present = r[1] != 0;
    return tile_word_of((unsigned)(r[1] << 8 | low));
}
