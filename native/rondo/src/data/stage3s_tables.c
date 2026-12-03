/*
 * stage3s_tables.c: the tables of stage 3's secret route's objects' overlay (stage3s_tables.h), at the addresses the original's
 * code read them at, in the objects' overlay.
 */
#include "data/data_internal.h"
#include "data/stage3s_tables.h"

#define RISING_BLOCK_Y 0xB144u          /* a word each (pixel low, then screen) */
#define LEVEL_BLOCK_Y 0xB1A2u
#define RISING_PIECE_LIST 0xB203u
#define BREAK_SPEEDS 0xB30Fu            /* four bytes a piece: X speed, then Y speed, low bytes first */

static uint16_t word_of(const uint8_t *p)
{
    return (uint16_t)(p[0] | p[1] << 8);
}

uint16_t stage3s_rising_block_y(unsigned arg)
{
    return word_of(overlay_bytes(RISING_BLOCK_Y) + (uint8_t)(arg << 1));
}

uint16_t stage3s_level_block_y(unsigned arg)
{
    return word_of(overlay_bytes(LEVEL_BLOCK_Y) + (uint8_t)(arg << 1));
}

const uint8_t *stage3s_rising_piece_list(void)
{
    return overlay_bytes(RISING_PIECE_LIST);
}

int16_t stage3s_break_vx(unsigned n)
{
    return (int16_t)word_of(overlay_bytes(BREAK_SPEEDS) + 4u * n);
}

int16_t stage3s_break_vy(unsigned n)
{
    return (int16_t)word_of(overlay_bytes(BREAK_SPEEDS) + 4u * n + 2u);
}

/* ---- the boss chain ---- */

#define CHAIN_ATTR_BY_HEIGHT 0xB3CBu    /* sixteen bytes */
#define CHAIN_PICKS 0xB84Bu             /* eight bytes */
#define CHAIN_ORBIT_PLACES 0xB894u      /* four bytes a side: X, then Y, low bytes first */
#define CHAIN_ORBIT_VX_ADD 0xB8E3u      /* a word a side */
#define CHAIN_ORBIT_TURN 0xB8E7u        /* a byte a side */
#define CHAIN_SHIFT 0xB912u             /* a word a side */
#define CHAIN_DIVE_VX 0xB970u           /* four words */
#define CHAIN_DIVE_VY 0xB978u           /* four words */
#define CHAIN_HITBOX_BY_SIGN 0xB9CDu
#define CHAIN_LEAP_X 0xBA3Eu
#define CHAIN_LEAP_VX_HIGH 0xBA40u
#define CHAIN_LEAP_VX_ADD 0xBA7Cu       /* a word a side */
#define CHAIN_PATTERNS 0xBD31u          /* eight addresses */
#define SEGMENT_LAG 0xBE24u             /* by the segment (the table's 21 bytes, then what follows them) */
#define SEGMENT_LAG_SHORT 0xBE99u
#define SEGMENT_FRAME 0xBE39u
#define SEGMENT_HALF_SIZE 0xBE4Fu
#define THROWN_VX 0xBFA2u               /* four words */

static const uint16_t chain_lists[CHAIN_LISTS] = {
    [CHAIN_LIST_RISE] = 0xB7ADu, [CHAIN_LIST_DIVE] = 0xB9B3u, [CHAIN_LIST_LAND] = 0xBA96u, [CHAIN_LIST_THROW] = 0xBAE6u,
    [CHAIN_LIST_SINK] = 0xBB45u, [CHAIN_LIST_LEAP] = 0xBC8Au, [CHAIN_LIST_DISSOLVE] = 0xBCD9u,
    [CHAIN_LIST_SEGMENT_STRUCK] = 0xBEFDu, [CHAIN_LIST_SEGMENT_FALL] = 0xBF4Eu, [CHAIN_LIST_THROWN_FLY] = 0xBFEFu,
    [CHAIN_LIST_THROWN_BREAK] = 0xC010u,
};

const uint8_t *stage3s_chain_list(Stage3sChainList list)
{
    return overlay_bytes(chain_lists[list]);
}

uint8_t stage3s_chain_attr_by_height(unsigned y_nibble)
{
    return overlay_bytes(CHAIN_ATTR_BY_HEIGHT)[y_nibble & 0x0Fu];
}

uint8_t stage3s_chain_pick(unsigned count)
{
    return overlay_bytes(CHAIN_PICKS)[count & 7u];
}

uint16_t stage3s_chain_orbit_x(unsigned side)
{
    return word_of(overlay_bytes(CHAIN_ORBIT_PLACES) + 4u * (side & 1u));
}

uint16_t stage3s_chain_orbit_y(unsigned side)
{
    return word_of(overlay_bytes(CHAIN_ORBIT_PLACES) + 4u * (side & 1u) + 2u);
}

int16_t stage3s_chain_orbit_vx_add(unsigned side)
{
    return (int16_t)word_of(overlay_bytes(CHAIN_ORBIT_VX_ADD) + 2u * (side & 1u));
}

uint8_t stage3s_chain_orbit_turn(unsigned side)
{
    return overlay_bytes(CHAIN_ORBIT_TURN)[side & 1u];
}

int16_t stage3s_chain_shift(unsigned side)
{
    return (int16_t)word_of(overlay_bytes(CHAIN_SHIFT) + 2u * (side & 1u));
}

int16_t stage3s_chain_dive_vx(unsigned pick)
{
    return (int16_t)word_of(overlay_bytes(CHAIN_DIVE_VX) + 2u * (pick & 3u));
}

int16_t stage3s_chain_dive_vy(unsigned pick)
{
    return (int16_t)word_of(overlay_bytes(CHAIN_DIVE_VY) + 2u * (pick & 3u));
}

uint8_t stage3s_chain_hitbox_by_sign(unsigned negative)
{
    return overlay_bytes(CHAIN_HITBOX_BY_SIGN)[negative & 1u];
}

uint8_t stage3s_chain_leap_x(unsigned side)
{
    return overlay_bytes(CHAIN_LEAP_X)[side & 1u];
}

uint8_t stage3s_chain_leap_vx_high(unsigned side)
{
    return overlay_bytes(CHAIN_LEAP_VX_HIGH)[side & 1u];
}

int16_t stage3s_chain_leap_vx_add(unsigned side)
{
    return (int16_t)word_of(overlay_bytes(CHAIN_LEAP_VX_ADD) + 2u * (side & 1u));
}

/* @routine 072C:5A5 (the dissolve's table at $BD31, 072C:5C1's address stepped as a whole word) */
TileWord stage3s_chain_pattern_word(unsigned pattern, unsigned word)
{
    uint16_t address = (uint16_t)(word_of(overlay_bytes((uint16_t)(CHAIN_PATTERNS + 2u * pattern))) + word);

    return tile_word_of(address);
}

uint8_t stage3s_segment_lag(unsigned segment)
{
    return overlay_bytes(SEGMENT_LAG)[segment & 0xFFu];
}

uint8_t stage3s_segment_lag_short(unsigned segment)
{
    return overlay_bytes(SEGMENT_LAG_SHORT)[segment & 0xFFu];
}

uint8_t stage3s_segment_frame(unsigned segment)
{
    return overlay_bytes(SEGMENT_FRAME)[segment & 0xFFu];
}

uint8_t stage3s_segment_half_size(unsigned frame_less_one)
{
    return overlay_bytes(SEGMENT_HALF_SIZE)[frame_less_one & 0xFFu];
}

int16_t stage3s_thrown_vx(unsigned n)
{
    return (int16_t)word_of(overlay_bytes(THROWN_VX) + 2u * (n & 0xFFu));
}
