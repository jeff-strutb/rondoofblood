/*
 * stage10_g3_tables.c: the tables of stage 10's objects' overlay that kinds $38 to $40 read (stage10_g3_tables.h), at the addresses the
 * original's code read them at, in the objects' overlay.
 */
#include "data/data_internal.h"
#include "data/stage10_g3_tables.h"

#define SHOOT_LIST 0xC30Au
#define FIRE_SPEEDS 0xC3E0u             /* $81 facing right, $7F facing left */
#define DOOR_LIST 0xC4C9u
#define ORBIT_LIST 0xC54Du
#define AWAY_LIST 0xC5F0u
#define AWAY_SPEEDS 0xC5B9u             /* words: $0400, $FC00 */
#define PULL_STEPS 0xC5ECu              /* words: $FFE0, $0020 */
#define SWALLOW_LIST 0xC695u
#define FALL_LIST 0xC792u
#define START_MOVES 0xC739u             /* four bytes a slot $10 to $18: X then Y, words */
#define START_SPEEDS 0xC75Du            /* the same */

static int16_t word_at(uint16_t address)
{
    const uint8_t *p = overlay_bytes(address);

    return (int16_t)(p[0] | p[1] << 8);
}

const uint8_t *stage10_g3_shoot_list(void) { return overlay_bytes(SHOOT_LIST); }
uint8_t stage10_g3_fire_speed(unsigned facing_left) { return overlay_bytes(FIRE_SPEEDS)[facing_left & 0xFFu]; }
const uint8_t *stage10_g3_door_list(void) { return overlay_bytes(DOOR_LIST); }
const uint8_t *stage10_g3_orbit_list(void) { return overlay_bytes(ORBIT_LIST); }
const uint8_t *stage10_g3_away_list(void) { return overlay_bytes(AWAY_LIST); }
const uint8_t *stage10_g3_swallow_list(void) { return overlay_bytes(SWALLOW_LIST); }
int16_t stage10_g3_away_speed(unsigned side) { return word_at((uint16_t)(AWAY_SPEEDS + ((side & 0xFFu) << 1))); }
int16_t stage10_g3_pull_step(unsigned side) { return word_at((uint16_t)(PULL_STEPS + ((side & 0xFFu) << 1))); }
const uint8_t *stage10_g3_fall_list(void) { return overlay_bytes(FALL_LIST); }

int16_t stage10_g3_start_move(unsigned index, unsigned axis)
{
    return word_at((uint16_t)(START_MOVES + (index & 0xFFu) + ((axis & 1u) << 1)));
}

int16_t stage10_g3_start_speed(unsigned index, unsigned axis)
{
    return word_at((uint16_t)(START_SPEEDS + (index & 0xFFu) + ((axis & 1u) << 1)));
}
