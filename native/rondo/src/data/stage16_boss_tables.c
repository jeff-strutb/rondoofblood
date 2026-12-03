/*
 * stage16_boss_tables.c: the tables of stage 16's boss (stage16_boss_tables.h), at the addresses the original's code read them at, in
 * the objects' overlay.
 */
#include "data/data_internal.h"
#include "data/stage16_boss_tables.h"

static uint16_t word_of(const uint8_t *p)
{
    return (uint16_t)(p[0] | p[1] << 8);
}

static const uint16_t lists[S16B_LISTS] = {
    [S16B_LIST_LOOK] = 0xB24Fu, [S16B_LIST_SPIT] = 0xB377u, [S16B_LIST_SPIT_AGAIN] = 0xB422u, [S16B_LIST_LEAP] = 0xB4E0u,
    [S16B_LIST_SINK] = 0xB695u, [S16B_LIST_PACE] = 0xB6E9u, [S16B_LIST_HOP_RISE] = 0xB7CEu, [S16B_LIST_HOP_FALL] = 0xB7D5u,
    [S16B_LIST_THROW_FIRST] = 0xB8ABu, [S16B_LIST_THROW_SECOND] = 0xB969u, [S16B_LIST_DYING] = 0xBA04u,
    [S16B_LIST_BURST] = 0xBA73u,
};

const uint8_t *stage16_boss_list(Stage16BossList list)
{
    return overlay_bytes(lists[list]);
}

#define CHANNELS 0xB175u
#define HIT_TIMES 0xA27Du
#define DROP_PLACES 0xB305u
#define AFTER_CUE 0xB33Eu
#define LAUNCH_VX 0xB4ABu               /* words */
#define CYCLE_STATES 0xB6D9u
#define HOP_VX 0xB6F6u                  /* words */
#define WALK_VX 0xB6FAu                 /* words */
#define CHOICES 0xB87Au

uint8_t stage16_boss_channel(unsigned frame_less_52) { return overlay_bytes(CHANNELS)[frame_less_52 & 0xFFu]; }
uint8_t stage16_boss_hit_time(unsigned hit) { return overlay_bytes(HIT_TIMES)[hit & 0xFFu]; }
uint8_t stage16_boss_drop_x(unsigned pick) { return overlay_bytes(DROP_PLACES)[pick & 0x07u]; }
uint8_t stage16_boss_after_cue(unsigned count) { return overlay_bytes(AFTER_CUE)[count & 0x0Fu]; }
int16_t stage16_boss_launch_vx(unsigned facing_left) { return (int16_t)word_of(overlay_bytes(LAUNCH_VX) + ((facing_left & 1u) << 1)); }
uint8_t stage16_boss_cycle_state(unsigned count) { return overlay_bytes(CYCLE_STATES)[count & 0x0Fu]; }
int16_t stage16_boss_hop_vx(unsigned facing_left) { return (int16_t)word_of(overlay_bytes(HOP_VX) + ((facing_left & 1u) << 1)); }
int16_t stage16_boss_walk_vx(unsigned facing_left) { return (int16_t)word_of(overlay_bytes(WALK_VX) + ((facing_left & 1u) << 1)); }
uint8_t stage16_boss_choice(unsigned count) { return overlay_bytes(CHOICES)[count & 0x07u]; }
