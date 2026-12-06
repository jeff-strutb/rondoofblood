/*
 * stage2s_tables.c: the tables of stage 2's secret route's objects' overlay (stage2s_tables.h), at the addresses the original's
 * code read them at, in the objects' overlay.
 */
#include "data/data_internal.h"
#include "data/stage2s_tables.h"

#define STRUCK_LIST 0xB136u
#define BOUNCER_LAUNCH_VX_HIGH 0xB92Eu  /* by the facing */
#define BOUNCER_VX_AFTER 0xB930u        /* a word by the facing */
#define BOUNCER_LIST 0xB97Eu
#define BOUNCER_VX 0xB989u              /* sixteen words */
#define BOUNCER_VY 0xB9A9u              /* eight words */
#define BOUNCER_FALL_LIST 0xB9F9u
#define BOUNCER_END_LIST 0xBA15u
#define FOLLOW_VX_HIGH 0xBA90u          /* four bytes */
#define AIM_STEPS 0xBB60u               /* $FF, then $01 */
#define LAUNCH_VX_HIGH 0xBBB6u          /* by the facing; the two after it are the speed after the launch */
#define FALL_LIST 0xBBF1u
#define TURN_SPEEDS 0xBBF7u             /* a byte every other one, by the side */
#define RUN_LIST 0xBC14u
#define FLINGS 0xBC69u                  /* four bytes a fling: X speed, then Y speed, low bytes first */

static uint16_t word_of(const uint8_t *p)
{
    return (uint16_t)(p[0] | p[1] << 8);
}

uint8_t stage2s_follow_vx_high(unsigned place)
{
    return overlay_bytes(FOLLOW_VX_HIGH)[place & 0xFFu];
}

uint8_t stage2s_aim_step(bool negative)
{
    return overlay_bytes(AIM_STEPS)[negative ? 1 : 0];
}

uint8_t stage2s_bouncer_launch_vx_high(unsigned facing_left)
{
    return overlay_bytes(BOUNCER_LAUNCH_VX_HIGH)[facing_left & 0xFFu];
}

int16_t stage2s_bouncer_vx_after(unsigned facing_left)
{
    return (int16_t)word_of(overlay_bytes(BOUNCER_VX_AFTER) + (uint8_t)(facing_left << 1));
}

const uint8_t *stage2s_bouncer_list(void)
{
    return overlay_bytes(BOUNCER_LIST);
}

int16_t stage2s_bouncer_vx(unsigned pick)
{
    return (int16_t)word_of(overlay_bytes(BOUNCER_VX) + ((pick & 0x0Fu) << 1));
}

int16_t stage2s_bouncer_vy(unsigned pick)
{
    return (int16_t)word_of(overlay_bytes(BOUNCER_VY) + ((pick & 0x07u) << 1));
}

const uint8_t *stage2s_bouncer_fall_list(void)
{
    return overlay_bytes(BOUNCER_FALL_LIST);
}

const uint8_t *stage2s_bouncer_end_list(void)
{
    return overlay_bytes(BOUNCER_END_LIST);
}

const uint8_t *stage2s_struck_list(void)
{
    return overlay_bytes(STRUCK_LIST);
}

uint8_t stage2s_launch_vx_high(unsigned facing_left)
{
    return overlay_bytes(LAUNCH_VX_HIGH)[facing_left & 0xFFu];
}

uint8_t stage2s_launch_vx_high_after(unsigned facing_left)
{
    return overlay_bytes(LAUNCH_VX_HIGH + 2u)[facing_left & 0xFFu];
}

const uint8_t *stage2s_fall_list(void)
{
    return overlay_bytes(FALL_LIST);
}

uint8_t stage2s_turn_speed_byte(unsigned side)
{
    return overlay_bytes(TURN_SPEEDS)[(uint8_t)(side << 1)];
}

const uint8_t *stage2s_run_list(void)
{
    return overlay_bytes(RUN_LIST);
}

Stage2sSpeed stage2s_fling(unsigned pick)
{
    const uint8_t *r = overlay_bytes(FLINGS) + (uint8_t)((pick & 7u) << 2);
    Stage2sSpeed speed = { (int16_t)word_of(r), (int16_t)word_of(r + 2) };

    return speed;
}

/* ---- the boss ---- */

#define BOSS_FRAME_LISTS 0xB169u        /* by the frame less 1 */
#define BOSS_WALK_SPEEDS 0xB462u        /* a byte every other one, by the facing */
#define BOSS_ATTACK_PICKS 0xB4ECu       /* eight bytes */
#define BOSS_JUMP_VX 0xB532u            /* a word by the facing */
#define BOSS_ATTR_COUNTS 0xB795u        /* three counts, then the three attributes */
#define BOSS_THROW_COUNTS 0xB7D7u       /* eight counts */
#define BOSS_THROW_SPEEDS 0xB7DFu       /* X then Y speed's high byte, a pair each */
#define BOSS_PATTERNS 0xB869u           /* 27 addresses */

static const uint16_t boss_lists[BOSS_LISTS] = {
    [BOSS_LIST_ENTER] = 0xB289u, [BOSS_LIST_SWOOP] = 0xB30Bu, [BOSS_LIST_WALK] = 0xB375u, [BOSS_LIST_TURN] = 0xB411u,
    [BOSS_LIST_CROUCH] = 0xB525u, [BOSS_LIST_RISE] = 0xB579u, [BOSS_LIST_DROP] = 0xB580u, [BOSS_LIST_SWEEP] = 0xB62Bu,
    [BOSS_LIST_THROW] = 0xB675u, [BOSS_LIST_SINK] = 0xB74Du,
};

const uint8_t *stage2s_boss_list(Stage2sBossList list)
{
    return overlay_bytes(boss_lists[list]);
}

uint8_t stage2s_boss_frame_list(uint8_t frame_less_one)
{
    return overlay_bytes(BOSS_FRAME_LISTS)[frame_less_one];
}

uint8_t stage2s_boss_walk_speed_byte(unsigned facing_left)
{
    return overlay_bytes(BOSS_WALK_SPEEDS)[(uint8_t)(facing_left << 1)];
}

int16_t stage2s_boss_jump_vx(unsigned facing_left)
{
    return (int16_t)word_of(overlay_bytes(BOSS_JUMP_VX) + (uint8_t)(facing_left << 1));
}

uint8_t stage2s_boss_attack_pick(unsigned count)
{
    return overlay_bytes(BOSS_ATTACK_PICKS)[count & 7u];
}

uint8_t stage2s_boss_attr_count(unsigned step)
{
    return overlay_bytes(BOSS_ATTR_COUNTS)[step];
}

uint8_t stage2s_boss_attr(unsigned step)
{
    return overlay_bytes(BOSS_ATTR_COUNTS + STAGE2S_BOSS_ATTR_STEPS)[step];
}

uint8_t stage2s_boss_throw_count(unsigned throw)
{
    return overlay_bytes(BOSS_THROW_COUNTS)[throw];
}

uint8_t stage2s_boss_throw_vx_high(unsigned throw)
{
    return overlay_bytes(BOSS_THROW_SPEEDS)[throw << 1];
}

uint8_t stage2s_boss_throw_vy_high(unsigned throw)
{
    return overlay_bytes(BOSS_THROW_SPEEDS)[(throw << 1) + 1u];
}

/* @routine 05CC:058 ErodePattern05CC058's table and 05CC:09F's address stepped as a whole word */
TileWord stage2s_boss_pattern_word(unsigned pattern, unsigned word)
{
    uint16_t address = (uint16_t)(word_of(overlay_bytes((uint16_t)(BOSS_PATTERNS + 2u * pattern))) + word);

    return tile_word_of(address);
}
