/*
 * stage10s_tables.c: the tables of stage 10's secret route's objects' overlay (stage10s_tables.h), at the addresses the original's
 * code read them at, in the objects' overlay.
 */
#include "data/data_internal.h"
#include "data/stage10s_tables.h"

static uint16_t word_of(const uint8_t *p)
{
    return (uint16_t)(p[0] | p[1] << 8);
}

static const uint16_t lists[S10_LISTS] = {
    [S10_LIST_DROP] = 0xBE8Cu, [S10_LIST_CHIP] = 0xC008u, [S10_LIST_BAT_WAKE] = 0xC103u, [S10_LIST_BAT_FLY] = 0xC170u,
    [S10_LIST_BAT_END] = 0xC192u, [S10_LIST_SPORE] = 0xC1F8u, [S10_LIST_SEEKER] = 0xC314u,
};

const uint8_t *stage10s_list(Stage10sList list)
{
    return overlay_bytes(lists[list]);
}

#define HOPPER_VX 0xBE55u               /* words */
#define ARM_BOXES 0xBF2Fu               /* four bytes a box */
#define CHIP_STEP_X 0xBFC9u
#define CHIP_ANGLE_BASE 0xBFF0u
#define BAT_ANGLE_BASE 0xC088u
#define BAT_COUNTS 0xC08Au
#define BAT_COUNTS_ARMED 0xC08Eu
#define BAT_SPEEDS 0xC092u              /* words */
#define SPORE_SPEEDS 0xC1D0u            /* words */
#define SEEKERS 0xC275u                 /* four bytes a seeker: X step, Y step, angle, unused */
#define RISER_LISTS 0xC4C1u             /* words: a list's address by its number */
#define RISER_LIST_NUMBERS 0xC4C5u
#define RISER_DX 0xC4D3u                /* words */
#define RISER_TURNS 0xC4E3u             /* words */

int16_t stage10s_hopper_vx(unsigned facing_left) { return (int16_t)word_of(overlay_bytes(HOPPER_VX) + (uint8_t)(facing_left << 1)); }

Stage10sBox stage10s_arm_box(unsigned frame_less_a6)
{
    const uint8_t *r = overlay_bytes(ARM_BOXES) + (uint8_t)(frame_less_a6 << 2);
    Stage10sBox box = { r[0], r[1], r[2], r[3] };

    return box;
}

uint8_t stage10s_chip_step_x(unsigned facing_left) { return overlay_bytes(CHIP_STEP_X)[facing_left & 0xFFu]; }
uint8_t stage10s_chip_angle_base(unsigned direction) { return overlay_bytes(CHIP_ANGLE_BASE)[direction & 1u]; }
uint8_t stage10s_bat_angle_base(unsigned side) { return overlay_bytes(BAT_ANGLE_BASE)[side & 1u]; }
uint8_t stage10s_bat_count(unsigned pick) { return overlay_bytes(BAT_COUNTS)[pick & 3u]; }
uint8_t stage10s_bat_count_armed(unsigned pick) { return overlay_bytes(BAT_COUNTS_ARMED)[pick & 3u]; }
uint16_t stage10s_bat_speed(unsigned pick) { return word_of(overlay_bytes(BAT_SPEEDS) + ((pick & 3u) << 1)); }
uint16_t stage10s_spore_speed(unsigned pick) { return word_of(overlay_bytes(SPORE_SPEEDS) + ((pick & 3u) << 1)); }
uint8_t stage10s_seeker_step_x(unsigned n) { return overlay_bytes(SEEKERS)[(uint8_t)(n << 2)]; }
uint8_t stage10s_seeker_step_y(unsigned n) { return overlay_bytes(SEEKERS)[(uint8_t)((n << 2) + 1u)]; }
uint8_t stage10s_seeker_angle(unsigned n) { return overlay_bytes(SEEKERS)[(uint8_t)((n << 2) + 2u)]; }
uint8_t stage10s_riser_list_number(unsigned pick) { return overlay_bytes(RISER_LIST_NUMBERS)[pick & 7u]; }
int16_t stage10s_riser_dx(unsigned pick) { return (int16_t)word_of(overlay_bytes(RISER_DX) + ((pick & 7u) << 1)); }
uint16_t stage10s_riser_turn(unsigned pick) { return word_of(overlay_bytes(RISER_TURNS) + ((pick & 7u) << 1)); }

const uint8_t *stage10s_riser_list(unsigned number)
{
    return overlay_bytes(word_of(overlay_bytes(RISER_LISTS) + (uint8_t)(number << 1)));
}

static const uint16_t boss_lists[S10B_LISTS] = {
    [S10B_LIST_RISE] = 0xB320u, [S10B_LIST_ROAR] = 0xB3D2u, [S10B_LIST_LEAVE] = 0xB4AAu, [S10B_LIST_FLY] = 0xB580u,
    [S10B_LIST_DIVE] = 0xB64Fu, [S10B_LIST_SINK] = 0xB697u, [S10B_LIST_COME_IN] = 0xB728u, [S10B_LIST_BREATHE] = 0xB777u,
    [S10B_LIST_SWING] = 0xB7E6u, [S10B_LIST_STRUCK] = 0xB814u, [S10B_LIST_LEAVE_AGAIN] = 0xB868u, [S10B_LIST_WALK] = 0xBA6Au,
    [S10B_LIST_LEAP] = 0xBBBDu, [S10B_LIST_STOMP] = 0xBC50u, [S10B_LIST_CROUCH] = 0xBC7Cu, [S10B_LIST_SCREAM] = 0xBCD6u,
    [S10B_LIST_FALL] = 0xBD97u,
};

const uint8_t *stage10s_boss_list(Stage10sBossList list)
{
    return overlay_bytes(boss_lists[list]);
}

#define BOSS_CUES 0xB1A9u
#define BOSS_RISE_CUES 0xB3A8u
#define BOSS_ROAR_CUES 0xB40Du
#define BOSS_TARGETS 0xB58Bu            /* four bytes a point: X then Y, words */
#define BOSS_LANDING_X 0xB90Bu
#define BOSS_BOXES 0xB958u              /* four bytes a box: X and Y offsets, half width and height */
#define BOSS_WALK_VX 0xBB48u            /* words */
#define BOSS_LEAP_VX 0xBB87u
#define BOSS_STOMP_VX 0xBC27u
#define BOSS_PATTERNS 0xBE15u           /* the pattern store's word address of each pattern */

uint8_t stage10s_boss_cue(uint8_t frame_less_one) { return overlay_bytes(BOSS_CUES)[frame_less_one]; }
uint8_t stage10s_boss_rise_cue(unsigned n) { return overlay_bytes(BOSS_RISE_CUES)[n]; }
uint8_t stage10s_boss_roar_cue(unsigned n) { return overlay_bytes(BOSS_ROAR_CUES)[n]; }
uint16_t stage10s_boss_target_x(unsigned n) { return word_of(overlay_bytes(BOSS_TARGETS) + ((n & 7u) << 2)); }
uint16_t stage10s_boss_target_y(unsigned n) { return word_of(overlay_bytes(BOSS_TARGETS) + ((n & 7u) << 2) + 2u); }
uint8_t stage10s_boss_landing_x(unsigned n) { return overlay_bytes(BOSS_LANDING_X)[n & 1u]; }

Stage10sBox stage10s_boss_box(uint8_t frame_less_94)
{
    const uint8_t *r = overlay_bytes(BOSS_BOXES) + (uint8_t)(frame_less_94 << 2);
    Stage10sBox box = { r[0], r[1], r[2], r[3] };

    return box;
}

int16_t stage10s_boss_walk_vx(unsigned facing_left) { return (int16_t)word_of(overlay_bytes(BOSS_WALK_VX) + (uint8_t)(facing_left << 1)); }
int16_t stage10s_boss_leap_vx(unsigned facing_left) { return (int16_t)word_of(overlay_bytes(BOSS_LEAP_VX) + (uint8_t)(facing_left << 1)); }
int16_t stage10s_boss_stomp_vx(unsigned side) { return (int16_t)word_of(overlay_bytes(BOSS_STOMP_VX) + (uint8_t)(side << 1)); }

TileWord stage10s_boss_pattern_word(unsigned pattern, unsigned word)
{
    uint16_t address = (uint16_t)(word_of(overlay_bytes((uint16_t)(BOSS_PATTERNS + (uint8_t)(pattern << 1)))) + word);

    return tile_word_of(address);
}
