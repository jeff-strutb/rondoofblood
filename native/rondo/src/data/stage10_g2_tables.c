/*
 * stage10_g2_tables.c: the tables of stage 10's objects' overlay (stage10_g2_tables.h), at the addresses the original's code read them
 * at, in the objects' overlay.
 */
#include "data/data_internal.h"
#include "data/stage10_g2_tables.h"

static uint16_t word_of(const uint8_t *p)
{
    return (uint16_t)(p[0] | p[1] << 8);
}

#define SHOOTER_BOX_SIZES 0xBAD9u       /* a size by the frame less $74 */
#define SHOOTER_BOXES 0xBB01u           /* half width, half height, a size */
#define SHOOTER_WALK_LIST 0xBB62u
#define SHOOTER_WALK_SPEEDS 0xBB6Bu
#define SHOOTER_PICK_SUBSTATES 0xBBCAu
#define SHOOTER_PICK_WAITS 0xBBD2u
#define SHOOTER_FIRE_TWICE_LIST 0xBBFCu
#define SHOOTER_FIRE_END_LIST 0xBC95u
#define SHOOTER_FIRE_FRAME_LIST 0xBCE1u
#define SIGNAL_SLOTS 0xBFD2u

Stage10G2Box stage10_g2_shooter_box(uint8_t frame)
{
    uint8_t size = overlay_bytes(SHOOTER_BOX_SIZES)[(uint8_t)(frame - 0x74u)];
    uint8_t at = (uint8_t)(size << 1);
    Stage10G2Box box = { overlay_bytes(SHOOTER_BOXES)[at], overlay_bytes(SHOOTER_BOXES)[(uint8_t)(at + 1u)] };

    return box;
}

const uint8_t *stage10_g2_shooter_walk_list(void) { return overlay_bytes(SHOOTER_WALK_LIST); }
int16_t stage10_g2_shooter_walk_vx(unsigned facing_left)
{
    return (int16_t)word_of(overlay_bytes(SHOOTER_WALK_SPEEDS) + (uint8_t)(facing_left << 1));
}
uint8_t stage10_g2_shooter_pick_substate(unsigned pick) { return overlay_bytes(SHOOTER_PICK_SUBSTATES)[pick & 7u]; }
uint8_t stage10_g2_shooter_pick_wait(unsigned pick) { return overlay_bytes(SHOOTER_PICK_WAITS)[pick & 7u]; }
const uint8_t *stage10_g2_shooter_fire_twice_list(void) { return overlay_bytes(SHOOTER_FIRE_TWICE_LIST); }
const uint8_t *stage10_g2_shooter_fire_end_list(void) { return overlay_bytes(SHOOTER_FIRE_END_LIST); }
const uint8_t *stage10_g2_shooter_fire_frame_list(void) { return overlay_bytes(SHOOTER_FIRE_FRAME_LIST); }
uint8_t stage10_g2_signal_slot(unsigned step) { return overlay_bytes(SIGNAL_SLOTS)[step & 0xFFu]; }

#define SHOT_START_VX_HIGH 0xBD74u      /* by the facing */
#define SHOT_START_VY_HIGH 0xBD76u      /* by the start argument */
#define SHOT_VX 0xBD78u                 /* words by the facing */
#define SHOT_STRUCK_VX 0xBD7Cu

uint8_t stage10_g2_shot_start_vx_high(unsigned facing_left) { return overlay_bytes(SHOT_START_VX_HIGH)[facing_left & 0xFFu]; }
uint8_t stage10_g2_shot_start_vy_high(unsigned arg) { return overlay_bytes(SHOT_START_VY_HIGH)[arg & 0xFFu]; }
int16_t stage10_g2_shot_vx(unsigned facing_left)
{
    return (int16_t)word_of(overlay_bytes(SHOT_VX) + (uint8_t)(facing_left << 1));
}
int16_t stage10_g2_shot_struck_vx(unsigned facing_left)
{
    return (int16_t)word_of(overlay_bytes(SHOT_STRUCK_VX) + (uint8_t)(facing_left << 1));
}

#define DRIFT_YS 0xD9E2u
#define DRIFT_SPEEDS 0xDA5Au
#define DRIFT_PLACES 0xD9D2u

uint8_t stage10_g2_drift_y(uint8_t index) { return overlay_bytes(DRIFT_YS)[index]; }
int16_t stage10_g2_drift_vx(unsigned pick)
{
    return (int16_t)word_of(overlay_bytes(DRIFT_SPEEDS) + (uint8_t)((pick & 3u) << 1));
}
uint16_t stage10_g2_drift_place(unsigned piece)
{
    return word_of(overlay_bytes(DRIFT_PLACES) + (uint8_t)(piece << 1));
}

#define WAVER_LIST_NUMBERS 0xD962u
#define WAVER_OFFSETS 0xD970u
#define WAVER_STEPS 0xD980u
#define WAVER_LISTS 0xDA62u

uint8_t stage10_g2_waver_list_number(unsigned pick) { return overlay_bytes(WAVER_LIST_NUMBERS)[pick & 7u]; }
int16_t stage10_g2_waver_offset(unsigned pick)
{
    return (int16_t)word_of(overlay_bytes(WAVER_OFFSETS) + (uint8_t)((pick & 7u) << 1));
}
uint16_t stage10_g2_waver_step(unsigned pick)
{
    return word_of(overlay_bytes(WAVER_STEPS) + (uint8_t)((pick & 7u) << 1));
}
const uint8_t *stage10_g2_waver_list(unsigned number)
{
    return overlay_bytes(word_of(overlay_bytes(WAVER_LISTS) + (uint8_t)(number << 1)));
}

#define SEGMENT_BOXES 0xC065u
#define SIGNAL_POINTS 0xC16Fu
#define HOMING_OFFSETS 0xC203u

Stage10G2SegmentBox stage10_g2_segment_box(uint8_t arg)
{
    const uint8_t *p = overlay_bytes(SEGMENT_BOXES) + (uint8_t)(arg << 2);
    Stage10G2SegmentBox box = { p[0], p[1], p[2], p[3] };

    return box;
}
Stage10G2Point stage10_g2_signal_point(unsigned pick)
{
    const uint8_t *p = overlay_bytes(SIGNAL_POINTS) + (uint8_t)(pick << 2);
    Stage10G2Point point = { word_of(p), word_of(p + 2) };

    return point;
}
uint16_t stage10_g2_homing_offset(unsigned arg)
{
    return word_of(overlay_bytes(HOMING_OFFSETS) + (uint8_t)((arg & 1u) << 1));
}

#define CROSS_SPEEDS 0xD7F3u
#define CROSS_PLACES 0xD7F7u
#define CROSS_STEPS 0xD7FBu

int16_t stage10_g2_cross_vx(unsigned facing_left)
{
    return (int16_t)word_of(overlay_bytes(CROSS_SPEEDS) + (uint8_t)(facing_left << 1));
}
uint16_t stage10_g2_cross_x(unsigned facing_left)
{
    return word_of(overlay_bytes(CROSS_PLACES) + (uint8_t)(facing_left << 1));
}
int16_t stage10_g2_cross_step(unsigned bit)
{
    return (int16_t)word_of(overlay_bytes(CROSS_STEPS) + (uint8_t)(bit << 1));
}
