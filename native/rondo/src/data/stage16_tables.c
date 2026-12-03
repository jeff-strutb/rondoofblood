/*
 * stage16_tables.c: the tables of stage 16's objects' overlay (stage16_tables.h), at the addresses the original's code read them at,
 * in the objects' overlay.
 */
#include "data/data_internal.h"
#include "data/stage16_tables.h"

static uint16_t word_of(const uint8_t *p)
{
    return (uint16_t)(p[0] | p[1] << 8);
}

static const uint16_t lists[S16_LISTS] = {
    [S16_LIST_EMITTER_RISE] = 0xBB3Cu, [S16_LIST_EMITTER_FLY] = 0xBBB1u, [S16_LIST_FLIGHT] = 0xBC38u,
    [S16_LIST_FLIGHT_SECOND] = 0xBC79u, [S16_LIST_WAVER] = 0xBD3Cu, [S16_LIST_GLOW] = 0xBD6Bu, [S16_LIST_GLOW_FIRST] = 0xBD98u,
    [S16_LIST_GLOW_SECOND] = 0xBE2Cu, [S16_LIST_FLICKER] = 0xBE8Bu, [S16_LIST_DART] = 0xBEFFu, [S16_LIST_HOPPER] = 0xBF8Fu,
    [S16_LIST_SPURT] = 0xC00Au,
};

const uint8_t *stage16_list(Stage16List list)
{
    return overlay_bytes(lists[list]);
}

#define SHIELD_BOXES 0xBAC0u            /* four bytes a box */
#define EMITTER_VX_HIGH 0xBB0Bu
#define EMITTER_VY_HIGH 0xBB0Du
#define EMITTER_VX 0xBB6Bu              /* words */
#define EMITTER_PULL 0xBB6Fu            /* words */
#define SCATTER_VX_HIGH 0xBC05u
#define FLIGHT_SECOND_PULL 0xBF3Fu      /* words */
#define GLOW_LIST_NUMBERS 0xBE1Cu
#define GLOW_BOXES 0xBE08u              /* four bytes a box */
#define FLICKER_DELAYS 0xBE6Cu
#define WAVER_VX_HIGH 0xBCDAu
#define WAVER_HEADINGS 0xBCDCu
#define WAVER_AIMS 0xBCECu
#define DART_VX_HIGH 0xBED4u
#define DART_ANGLES 0xBED6u
#define HOPPER_VX_HIGH 0xBF39u
#define HOPPER_VX 0xBF3Bu               /* words */
#define SPURT_VX 0xBFD5u                /* words */
#define ORBITER_ANGLES 0xC054u
#define ORBITER_PLACES 0xC058u          /* two bytes: X, Y */
#define ORBITER_SIDES 0xC0C1u
#define BUBBLE_LISTS 0xC11Du            /* words: a list's address by the start argument */

Stage16Box stage16_shield_box(unsigned start_arg)
{
    const uint8_t *r = overlay_bytes(SHIELD_BOXES) + (uint8_t)(start_arg << 2);
    Stage16Box box = { r[2], r[3], r[0], r[1] };

    return box;
}

uint8_t stage16_emitter_vx_high(unsigned facing_left) { return overlay_bytes(EMITTER_VX_HIGH)[facing_left & 0xFFu]; }
uint8_t stage16_emitter_vy_high(unsigned slot_less_30) { return overlay_bytes(EMITTER_VY_HIGH)[slot_less_30 & 0xFFu]; }
int16_t stage16_emitter_vx(unsigned facing_left) { return (int16_t)word_of(overlay_bytes(EMITTER_VX) + (uint8_t)(facing_left << 1)); }
int16_t stage16_emitter_pull(unsigned facing_left) { return (int16_t)word_of(overlay_bytes(EMITTER_PULL) + (uint8_t)(facing_left << 1)); }

uint8_t stage16_scatter_vx_high(unsigned facing_left) { return overlay_bytes(SCATTER_VX_HIGH)[facing_left & 0xFFu]; }
int16_t stage16_flight_second_pull(unsigned facing_left)
{
    return (int16_t)word_of(overlay_bytes(FLIGHT_SECOND_PULL) + (uint8_t)(facing_left << 1));
}

uint8_t stage16_glow_list_number(unsigned frame_less_73) { return overlay_bytes(GLOW_LIST_NUMBERS)[frame_less_73 & 0xFFu]; }

Stage16Box stage16_glow_box(unsigned frame_less_7f)
{
    const uint8_t *r = overlay_bytes(GLOW_BOXES) + (uint8_t)(frame_less_7f << 2);
    Stage16Box box = { r[0], r[1], r[2], r[3] };

    return box;
}

uint8_t stage16_flicker_delay(unsigned start_arg) { return overlay_bytes(FLICKER_DELAYS)[start_arg & 0xFFu]; }

uint8_t stage16_waver_vx_high(unsigned facing_left) { return overlay_bytes(WAVER_VX_HIGH)[facing_left & 0xFFu]; }
uint8_t stage16_waver_heading(unsigned index) { return overlay_bytes(WAVER_HEADINGS)[index & 0xFFu]; }
uint8_t stage16_waver_aim(unsigned facing_left) { return overlay_bytes(WAVER_AIMS)[facing_left & 0xFFu]; }

uint8_t stage16_dart_vx_high(unsigned facing_left) { return overlay_bytes(DART_VX_HIGH)[facing_left & 0xFFu]; }
uint8_t stage16_dart_angle(unsigned index) { return overlay_bytes(DART_ANGLES)[index & 0xFFu]; }

uint8_t stage16_hopper_vx_high(unsigned facing_left) { return overlay_bytes(HOPPER_VX_HIGH)[facing_left & 0xFFu]; }
int16_t stage16_hopper_vx(unsigned facing_left) { return (int16_t)word_of(overlay_bytes(HOPPER_VX) + (uint8_t)(facing_left << 1)); }

int16_t stage16_spurt_vx(unsigned index) { return (int16_t)word_of(overlay_bytes(SPURT_VX) + (index & 0xFFu)); }

uint8_t stage16_orbiter_angle(unsigned index) { return overlay_bytes(ORBITER_ANGLES)[index & 0xFFu]; }
uint8_t stage16_orbiter_x(unsigned index) { return overlay_bytes(ORBITER_PLACES)[(uint8_t)(index << 1)]; }
uint8_t stage16_orbiter_y(unsigned index) { return overlay_bytes(ORBITER_PLACES)[(uint8_t)(index << 1) + 1u]; }
uint8_t stage16_orbiter_side(unsigned index) { return overlay_bytes(ORBITER_SIDES)[index & 0xFFu]; }

const uint8_t *stage16_bubble_list(unsigned start_arg)
{
    return overlay_bytes(word_of(overlay_bytes(BUBBLE_LISTS) + (uint8_t)(start_arg << 1)));
}
