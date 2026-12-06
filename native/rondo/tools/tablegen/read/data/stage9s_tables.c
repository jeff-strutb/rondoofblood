/*
 * stage9s_tables.c: the tables of stage 9's secret route's objects' overlay (stage9s_tables.h), at the addresses the original's
 * code read them at, in the objects' overlay.
 */
#include "data/data_internal.h"
#include "data/stage9s_tables.h"

static uint16_t word_of(const uint8_t *p)
{
    return (uint16_t)(p[0] | p[1] << 8);
}

#define LISTS 0xBA0Au                   /* a list's address by its index */
#define BREAK_VX 0xB18Au                /* words */
#define BREAK_VY 0xB192u
#define HANGING_FRAMES 0xB76Cu
#define HANGING_WAITS 0xB771u
#define DROP_LISTS 0xB919u
#define DROP_FACINGS 0xB91Du
#define DROP_STEPS_X 0xB921u
#define DROP_VX 0xB925u                 /* words */
#define DROP_VY 0xB92Du
#define DROP_SPARK_VX_HIGH 0xB90Du
#define SHARD_FRAMES 0xBA03u
#define SHARD_STEPS_X 0xB9D9u
#define SHARD_STEPS_Y 0xB9E0u
#define SHARD_VX 0xB9E7u                /* words */
#define SHARD_VY 0xB9F5u
#define PIECE_FRAMES 0xC4AAu
#define PIECE_VX 0xC4ACu                /* words */
#define PIECE_VY 0xC4B0u
#define PIECE_FLOORS 0xC4B4u
#define RISING_VY 0xC513u               /* words */
#define RISING_VX 0xC51Bu
#define BOSS_LISTS 0xC585u              /* a list's address by its index */
#define BOSS_HITTABLE 0xBBB0u
#define BOSS_BOX_BY_FRAME 0xC545u       /* the box's number by the frame */
#define BOSS_BOXES 0xC575u              /* four bytes a box: half width, half height, X and Y offsets */
#define BOSS_TURN_STEPS 0xBD60u
#define BOSS_WALL_DX 0xC357u            /* words */
#define BOSS_HOP_VX 0xBFC2u             /* words */
#define BOSS_THROW_SLOWING 0xBE61u      /* words */
#define BOSS_LUNGE_SLOWING 0xC160u
#define BOSS_HURT_SLOWING 0xC222u

const uint8_t *stage9s_list(unsigned index)
{
    return overlay_bytes(word_of(overlay_bytes(LISTS) + (uint8_t)(index << 1)));
}

Stage9sSpeed stage9s_break_speed(unsigned piece)
{
    uint8_t at = (uint8_t)(piece << 1);
    Stage9sSpeed s = { (int16_t)word_of(overlay_bytes(BREAK_VX) + at), (int16_t)word_of(overlay_bytes(BREAK_VY) + at) };

    return s;
}

uint8_t stage9s_hanging_frame(unsigned arg) { return overlay_bytes(HANGING_FRAMES)[arg & 0xFFu]; }
uint8_t stage9s_hanging_wait(unsigned arg) { return overlay_bytes(HANGING_WAITS)[arg & 0xFFu]; }
uint8_t stage9s_drop_list(unsigned arg) { return overlay_bytes(DROP_LISTS)[arg & 0xFFu]; }
uint8_t stage9s_drop_facing(unsigned arg) { return overlay_bytes(DROP_FACINGS)[arg & 0xFFu]; }
uint8_t stage9s_drop_step_x(unsigned arg) { return overlay_bytes(DROP_STEPS_X)[arg & 0xFFu]; }

Stage9sSpeed stage9s_drop_speed(unsigned arg)
{
    uint8_t at = (uint8_t)(arg << 1);
    Stage9sSpeed s = { (int16_t)word_of(overlay_bytes(DROP_VX) + at), (int16_t)word_of(overlay_bytes(DROP_VY) + at) };

    return s;
}

uint8_t stage9s_drop_spark_vx_high(unsigned arg) { return overlay_bytes(DROP_SPARK_VX_HIGH)[arg & 0xFFu]; }
uint8_t stage9s_shard_frame(unsigned arg) { return overlay_bytes(SHARD_FRAMES)[arg & 0xFFu]; }
uint8_t stage9s_shard_step_x(unsigned arg) { return overlay_bytes(SHARD_STEPS_X)[arg & 0xFFu]; }
uint8_t stage9s_shard_step_y(unsigned arg) { return overlay_bytes(SHARD_STEPS_Y)[arg & 0xFFu]; }

Stage9sSpeed stage9s_shard_speed(unsigned arg)
{
    uint8_t at = (uint8_t)(arg << 1);
    Stage9sSpeed s = { (int16_t)word_of(overlay_bytes(SHARD_VX) + at), (int16_t)word_of(overlay_bytes(SHARD_VY) + at) };

    return s;
}

uint8_t stage9s_piece_frame(unsigned arg) { return overlay_bytes(PIECE_FRAMES)[arg & 0xFFu]; }

Stage9sSpeed stage9s_piece_speed(unsigned arg)
{
    uint8_t at = (uint8_t)(arg << 1);
    Stage9sSpeed s = { (int16_t)word_of(overlay_bytes(PIECE_VX) + at), (int16_t)word_of(overlay_bytes(PIECE_VY) + at) };

    return s;
}

uint8_t stage9s_piece_floor(unsigned arg) { return overlay_bytes(PIECE_FLOORS)[arg & 0xFFu]; }

Stage9sSpeed stage9s_rising_speed(unsigned pick)
{
    uint8_t at = (uint8_t)((pick & 3u) << 1);
    Stage9sSpeed s = { (int16_t)word_of(overlay_bytes(RISING_VX) + at), (int16_t)word_of(overlay_bytes(RISING_VY) + at) };

    return s;
}

const uint8_t *stage9s_boss_list(unsigned index)
{
    return overlay_bytes(word_of(overlay_bytes(BOSS_LISTS) + (uint8_t)(index << 1)));
}

uint8_t stage9s_boss_hittable(unsigned state) { return overlay_bytes(BOSS_HITTABLE)[state & 0xFFu]; }

Stage9sBox stage9s_boss_box(uint8_t frame)
{
    const uint8_t *r = overlay_bytes(BOSS_BOXES) + (uint8_t)(overlay_bytes(BOSS_BOX_BY_FRAME)[frame] << 2);
    Stage9sBox box = { r[0], r[1], r[2], r[3] };

    return box;
}

uint8_t stage9s_boss_turns_at(uint8_t step) { return overlay_bytes(BOSS_TURN_STEPS)[step]; }
int16_t stage9s_boss_wall_dx(unsigned index) { return (int16_t)word_of(overlay_bytes(BOSS_WALL_DX) + (index & 0xFFu)); }
int16_t stage9s_boss_hop_vx(unsigned band) { return (int16_t)word_of(overlay_bytes(BOSS_HOP_VX) + ((band & 3u) << 1)); }
int16_t stage9s_boss_throw_slowing(unsigned facing_left) { return (int16_t)word_of(overlay_bytes(BOSS_THROW_SLOWING) + (uint8_t)(facing_left << 1)); }
int16_t stage9s_boss_lunge_slowing(unsigned facing_left) { return (int16_t)word_of(overlay_bytes(BOSS_LUNGE_SLOWING) + (uint8_t)(facing_left << 1)); }
int16_t stage9s_boss_hurt_slowing(unsigned facing_left) { return (int16_t)word_of(overlay_bytes(BOSS_HURT_SLOWING) + (uint8_t)(facing_left << 1)); }
