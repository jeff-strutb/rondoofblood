/*
 * stage5s_tables.c: the tables of stage 5's secret route's objects' overlay (stage5s_tables.h), at the addresses the original's
 * code read them at, in the objects' overlay.
 */
#include "data/data_internal.h"
#include "data/stage5s_tables.h"

static uint16_t word_of(const uint8_t *p)
{
    return (uint16_t)(p[0] | p[1] << 8);
}

static const uint16_t lists[S5_LISTS] = {
    [S5_LIST_STANDING_A] = 0xB70Bu, [S5_LIST_STANDING_B] = 0xB718u, [S5_LIST_SPARK] = 0xB781u,
    [S5_LIST_DROP_FALL] = 0xB9F2u, [S5_LIST_DROP_END] = 0xBA14u, [S5_LIST_SHARD] = 0xBB0Du, [S5_LIST_RIDER] = 0xBB33u,
    [S5_LIST_FLASH] = 0xBC00u, [S5_LIST_STILL] = 0xC112u,
};

const uint8_t *stage5s_list(Stage5sList list)
{
    return overlay_bytes(lists[list]);
}

#define STANDING_PICKS 0xB6FFu          /* by slot $10's state: an offset into the two list words at $B707 */

Stage5sList stage5s_standing_list(uint8_t boss_state)
{
    return overlay_bytes(STANDING_PICKS)[boss_state] == 0 ? S5_LIST_STANDING_A : S5_LIST_STANDING_B;
}

#define SHAKES 0xB531u                  /* four words */
#define WAKER_STEPS 0xB59Bu             /* X then Y speed's high byte, a pair by the start argument */
#define WAKER_SWINGS 0xB614u            /* four bytes by the start argument */

uint16_t stage5s_shake(unsigned phase)
{
    return word_of(overlay_bytes(SHAKES) + ((phase & 3u) << 1));
}

uint8_t stage5s_waker_vx_high(unsigned arg)
{
    return overlay_bytes(WAKER_STEPS)[(uint8_t)(arg << 1)];
}

uint8_t stage5s_waker_vy_high(unsigned arg)
{
    return overlay_bytes(WAKER_STEPS)[(uint8_t)((arg << 1) + 1u)];
}

Stage5sSwing stage5s_waker_swing(unsigned arg)
{
    const uint8_t *r = overlay_bytes(WAKER_SWINGS) + (uint8_t)(arg << 2);
    Stage5sSwing s = { r[0], r[1], r[2], r[3] };

    return s;
}

#define SPARK_VX 0xB74Eu                /* a word by the facing */
#define FOLLOWER_HITBOXES 0xBC8Bu       /* four bytes a frame */
#define BUBBLE_WAITS 0xB801u
#define TAIL_WAITS 0xB888u
#define TAIL_TURNS 0xB8E4u              /* eight words */
#define TAIL_LEAD_VX_HIGH 0xB923u
#define TAIL_FALLS 0xB950u              /* four bytes a part: X speed, then Y speed */
#define DROP_VX_HIGH 0xB9BDu
#define BIT_WAITS 0xBA51u
#define SHARD_STEPS 0xBAB5u             /* X then Y speed's high byte, a pair a shard */
#define SHARD_SPEEDS 0xBAC5u            /* four bytes a shard */
#define SCATTER_SPEEDS 0xBB99u          /* four bytes a pick */
#define SWIMMER_LISTS 0xC103u           /* an address by the phase */
#define SWIMMER_VX 0xC0DEu              /* a word by the phase (four bytes a phase) and the facing */

int16_t stage5s_spark_vx(unsigned facing_left)
{
    return (int16_t)word_of(overlay_bytes(SPARK_VX) + ((facing_left & 0xFFu) << 1));
}

Stage5sHitbox stage5s_follower_hitbox(uint8_t frame_less_five)
{
    const uint8_t *r = overlay_bytes(FOLLOWER_HITBOXES) + (uint8_t)(frame_less_five << 2);
    Stage5sHitbox box = { r[0], r[1], r[2], r[3] };

    return box;
}

uint8_t stage5s_bubble_wait(unsigned n)
{
    return overlay_bytes(BUBBLE_WAITS)[n & 0xFFu];
}

uint8_t stage5s_tail_wait(unsigned n)
{
    return overlay_bytes(TAIL_WAITS)[n & 0xFFu];
}

uint16_t stage5s_tail_turn(unsigned step)
{
    return word_of(overlay_bytes(TAIL_TURNS) + ((step & 7u) << 1));
}

uint8_t stage5s_tail_lead_vx_high(unsigned facing_left)
{
    return overlay_bytes(TAIL_LEAD_VX_HIGH)[facing_left & 0xFFu];
}

Stage5sSpeed stage5s_tail_fall(unsigned n)
{
    const uint8_t *r = overlay_bytes(TAIL_FALLS) + (uint8_t)(n << 2);
    Stage5sSpeed s = { (int16_t)word_of(r), (int16_t)word_of(r + 2) };

    return s;
}

uint8_t stage5s_drop_vx_high(unsigned facing_left)
{
    return overlay_bytes(DROP_VX_HIGH)[facing_left & 0xFFu];
}

uint8_t stage5s_bit_wait(unsigned n)
{
    return overlay_bytes(BIT_WAITS)[n & 0xFFu];
}

uint8_t stage5s_shard_step_x(unsigned n)
{
    return overlay_bytes(SHARD_STEPS)[(uint8_t)(n << 1)];
}

uint8_t stage5s_shard_step_y(unsigned n)
{
    return overlay_bytes(SHARD_STEPS)[(uint8_t)((n << 1) + 1u)];
}

Stage5sSpeed stage5s_shard_speed(unsigned n)
{
    const uint8_t *r = overlay_bytes(SHARD_SPEEDS) + (uint8_t)(n << 2);
    Stage5sSpeed s = { (int16_t)word_of(r), (int16_t)word_of(r + 2) };

    return s;
}

Stage5sSpeed stage5s_scatter_speed(unsigned pick)
{
    const uint8_t *r = overlay_bytes(SCATTER_SPEEDS) + ((pick & 0x0Fu) << 2);
    Stage5sSpeed s = { (int16_t)word_of(r), (int16_t)word_of(r + 2) };

    return s;
}

const uint8_t *stage5s_swimmer_list(unsigned phase)
{
    return overlay_bytes(word_of(overlay_bytes(SWIMMER_LISTS) + (uint8_t)(phase << 1)));
}

int16_t stage5s_swimmer_vx(unsigned phase, unsigned facing_left)
{
    return (int16_t)word_of(overlay_bytes(SWIMMER_VX) + (uint8_t)((phase << 2) + (facing_left << 1)));
}

/* ---- the boss ---- */

#define BOSS_FACES 0xAD70u              /* by its state */
#define BOSS_HIT_ROWS 0xADB0u           /* by its state */
#define BOSS_HIT_STATES 0xADC8u         /* by the row */
#define BOSS_HEALTH_MARKS 0xAE09u       /* two thresholds, then the three states they lead to */
#define BOSS_HEALTH_STATES 0xAE0Bu
#define BOSS_HITBOXES 0xBC13u           /* four bytes by the frame less 5 */
#define BOSS_MOVE_WAITS 0xAF24u         /* four bytes */
#define BOSS_MOVES 0xAF28u              /* state, then sound, a pair by the random bit */
#define BOSS_SPIT_TIMERS 0xAFB9u
#define BOSS_SWIM_PICKS 0xB15Fu
#define BOSS_SWIM_VX 0xB1BFu            /* four words */
#define BOSS_WAVES 0xB3B4u              /* four bytes a wave: the speed, then the step, words */
#define BOSS_THROW_COUNTS 0xB4E7u
#define BOSS_THROW_SPEEDS 0xB4EFu       /* X then Y speed's high byte */

static const uint16_t boss_lists[S5B_LISTS] = {
    [S5B_LIST_WALK] = 0xAEC3u, [S5B_LIST_SPIT] = 0xAF89u, [S5B_LIST_ROAR] = 0xAFFEu, [S5B_LIST_HURT] = 0xB060u,
    [S5B_LIST_DROP] = 0xB101u, [S5B_LIST_SWIM] = 0xB13Bu, [S5B_LIST_RISE] = 0xB31Cu, [S5B_LIST_STRUCK] = 0xB41Cu,
};

const uint8_t *stage5s_boss_list(Stage5sBossList list)
{
    return overlay_bytes(boss_lists[list]);
}

uint8_t stage5s_boss_faces(uint8_t state)
{
    return overlay_bytes(BOSS_FACES)[state];
}

uint8_t stage5s_boss_hit_row(uint8_t state)
{
    return overlay_bytes(BOSS_HIT_ROWS)[state];
}

uint8_t stage5s_boss_hit_state(uint8_t row)
{
    return overlay_bytes(BOSS_HIT_STATES)[row];
}

uint8_t stage5s_boss_health_mark(unsigned passed)
{
    return overlay_bytes(BOSS_HEALTH_MARKS)[passed & 0xFFu];
}

uint8_t stage5s_boss_health_state(unsigned passed)
{
    return overlay_bytes(BOSS_HEALTH_STATES)[passed & 0xFFu];
}

Stage5sHitbox stage5s_boss_hitbox(uint8_t frame_less_five)
{
    const uint8_t *r = overlay_bytes(BOSS_HITBOXES) + (uint8_t)(frame_less_five << 2);
    Stage5sHitbox box = { r[0], r[1], r[2], r[3] };

    return box;
}

uint8_t stage5s_boss_move_state(unsigned pick)
{
    return overlay_bytes(BOSS_MOVES)[(pick & 1u) << 1];
}

uint8_t stage5s_boss_move_sound(unsigned pick)
{
    return overlay_bytes(BOSS_MOVES)[((pick & 1u) << 1) + 1u];
}

uint8_t stage5s_boss_move_wait(unsigned pick)
{
    return overlay_bytes(BOSS_MOVE_WAITS)[pick & 3u];
}

uint8_t stage5s_boss_spit_timer(unsigned index)
{
    return overlay_bytes(BOSS_SPIT_TIMERS)[index];
}

uint8_t stage5s_boss_swim_pick(unsigned pick)
{
    return overlay_bytes(BOSS_SWIM_PICKS)[pick & 0x0Fu];
}

int16_t stage5s_boss_swim_vx(unsigned pick)
{
    return (int16_t)word_of(overlay_bytes(BOSS_SWIM_VX) + ((pick & 3u) << 1));
}

uint16_t stage5s_boss_wave_speed(unsigned wave)
{
    return word_of(overlay_bytes(BOSS_WAVES) + ((wave & 3u) << 2));
}

uint16_t stage5s_boss_wave_step(unsigned wave)
{
    return word_of(overlay_bytes(BOSS_WAVES) + ((wave & 3u) << 2) + 2u);
}

uint8_t stage5s_boss_throw_count(unsigned n)
{
    return overlay_bytes(BOSS_THROW_COUNTS)[n];
}

uint8_t stage5s_boss_throw_vx_high(unsigned n)
{
    return overlay_bytes(BOSS_THROW_SPEEDS)[n << 1];
}

uint8_t stage5s_boss_throw_vy_high(unsigned n)
{
    return overlay_bytes(BOSS_THROW_SPEEDS)[(n << 1) + 1u];
}
