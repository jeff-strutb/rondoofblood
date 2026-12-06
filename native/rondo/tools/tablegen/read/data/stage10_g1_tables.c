/*
 * stage10_g1_tables.c: the tables of stage 10's objects' overlay that kinds $23 to $2E read (stage10_g1_tables.h), at the addresses the
 * original's code read them at, in the objects' overlay.
 */
#include "data/data_internal.h"
#include "data/stage10_g1_tables.h"

#define WALK_SPEEDS 0xB0FCu             /* $FC, $04 */
#define WALK_LIST 0xB0FEu
#define WAIT_LIST 0xB13Au
#define BOX_OFFSETS 0xB1E8u             /* a pair a frame from 6 */
#define BEAT_SPEEDS 0xB249u             /* four bytes: the X speed, the Y speed, low byte first */
#define CHASE_LIST 0xB3E3u
#define CHASE_OFFSETS 0xB406u           /* four bytes a pick: X then Y, low byte first */
#define SLOW_STEPS 0xB59Bu              /* a word by the facing */
#define SIDE_SPEEDS 0xB755u             /* a word by the row */
#define LEAP_SPEEDS 0xB7C8u             /* a word by the side */
#define SPLIT_HALVES 0xB4C8u            /* the halves' columns, two bytes each: start argument, count, X high, X low, Y high, Y low */
#define BOX_DX 0xB81Du
#define BOX_DY 0xB823u
#define BOX_HALF_W 0xB829u
#define BOX_HALF_H 0xB82Fu
#define BOX_TOUCH_HIT 0xB835u           /* the original's OBJ_WORK_C */
#define BOX_TOUCH_VALUE 0xB83Bu         /* the original's OBJ_WORK_B */
#define BOX_ROWS 0xB841u                /* the row by the frame less $25 */
#define BOX_FIRST_FRAME 0x25u
#define ROW_LISTS 0xB88Fu               /* a list's address by the row */
#define FISH_LISTS 0xBA08u              /* a list's address by the start argument, doubled */
#define SPIT_LIST 0xBA70u

static uint16_t word_of(const uint8_t *p)
{
    return (uint16_t)(p[0] | p[1] << 8);
}

uint8_t stage10_g1_walk_speed_high(unsigned side) { return overlay_bytes(WALK_SPEEDS)[side & 0xFFu]; }
const uint8_t *stage10_g1_walk_list(void) { return overlay_bytes(WALK_LIST); }
const uint8_t *stage10_g1_wait_list(void) { return overlay_bytes(WAIT_LIST); }

Stage10G1BoxOffset stage10_g1_box_offset(unsigned index)
{
    const uint8_t *p = overlay_bytes(BOX_OFFSETS) + (uint8_t)(index << 1);
    Stage10G1BoxOffset box = { p[0], p[1] };

    return box;
}

Stage10G1Speeds stage10_g1_beat_speeds(uint8_t index)
{
    const uint8_t *p = overlay_bytes(BEAT_SPEEDS) + index;
    Stage10G1Speeds speeds = { (int16_t)word_of(p), (int16_t)word_of(p + 2) };

    return speeds;
}

const uint8_t *stage10_g1_chase_list(void) { return overlay_bytes(CHASE_LIST); }

Stage10G1ChaseOffset stage10_g1_chase_offset(unsigned pick)
{
    const uint8_t *p = overlay_bytes(CHASE_OFFSETS) + (uint8_t)(pick << 2);
    Stage10G1ChaseOffset offset = { word_of(p), word_of(p + 2) };

    return offset;
}

const uint8_t *stage10_g1_row_list(uint8_t row)
{
    return overlay_bytes(word_of(overlay_bytes(ROW_LISTS) + row));
}

Stage10G1FrameBox stage10_g1_frame_box(uint8_t frame)
{
    unsigned row = overlay_bytes(BOX_ROWS)[(uint8_t)(frame - BOX_FIRST_FRAME)];
    Stage10G1FrameBox box = { overlay_bytes(BOX_DX)[row], overlay_bytes(BOX_DY)[row], overlay_bytes(BOX_HALF_W)[row],
                              overlay_bytes(BOX_HALF_H)[row], overlay_bytes(BOX_TOUCH_HIT)[row], overlay_bytes(BOX_TOUCH_VALUE)[row] };

    return box;
}

int16_t stage10_g1_slow_step(unsigned facing) { return (int16_t)word_of(overlay_bytes(SLOW_STEPS) + ((facing & 1u) << 1)); }
int16_t stage10_g1_side_speed(uint8_t entry) { return (int16_t)word_of(overlay_bytes(SIDE_SPEEDS) + entry); }
int16_t stage10_g1_leap_speed(unsigned side) { return (int16_t)word_of(overlay_bytes(LEAP_SPEEDS) + ((side & 1u) << 1)); }

Stage10G1Half stage10_g1_half(unsigned piece)
{
    const uint8_t *p = overlay_bytes(SPLIT_HALVES);
    Stage10G1Half half = { p[piece], p[2u + piece], (int16_t)(p[4u + piece] << 8 | p[6u + piece]),
                           (int16_t)(p[8u + piece] << 8 | p[10u + piece]) };

    return half;
}

const uint8_t *stage10_g1_fish_list(uint8_t start_arg)
{
    return overlay_bytes(word_of(overlay_bytes(FISH_LISTS) + (uint8_t)(start_arg << 1)));
}

const uint8_t *stage10_g1_spit_list(void) { return overlay_bytes(SPIT_LIST); }
