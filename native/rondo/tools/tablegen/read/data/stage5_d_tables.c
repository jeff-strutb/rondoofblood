/*
 * stage5_d_tables.c: the tables of zStage 5's objects of stage05_objects_d (stage5_d_tables.h), at the addresses the original's code
 * read them at, in the objects' overlay.
 */
#include "data/data_internal.h"
#include "data/object_tables.h"
#include "data/stage5_d_tables.h"

#define WALK_SPEEDS 0xD135u
#define WALK_LIST 0xD137u
#define NEXT_ATTACKS 0xD1C0u
#define SLASH_LIST 0xD200u
#define SLASH_SPEEDS 0xD219u
#define BACKSTEP_LIST 0xD23Du
#define BACKSTEP_SPEEDS 0xD24Au
#define THRUST_SPEEDS 0xD283u
#define THRUST_LIST 0xD285u
#define THROW_LIST 0xD30Au
#define ATTACK_PAUSES 0xD340u
#define RAIN_LIST 0xD386u
#define RAIN_COUNTS 0xD3CBu
#define RAIN_SPEEDS 0xD3D3u
#define STRIP_PLACES 0xD465u
#define DAGGER_SPEEDS 0xD4DDu
#define DAGGER_LIST 0xD511u
#define DAGGER_BOXES 0xD71Du
#define HOP_SPEEDS 0xD565u
#define SHIELD_BOXES 0xD691u
#define WAITS 0xD770u
#define WALK_PAUSE_LISTS 0xD7D3u        /* a word per argument: the address of a list */

#define BOX_BYTES 4u                    /* a hit box's row: X offset, Y offset, half width, half height */

static uint8_t byte_at(unsigned address)
{
    return *overlay_bytes((uint16_t)address);
}

static uint16_t word_at(unsigned address)
{
    return (uint16_t)(byte_at(address) | byte_at(address + 1u) << 8);
}

uint8_t stage5_d_walk_speed(uint8_t direction) { return byte_at(WALK_SPEEDS + direction); }
const uint8_t *stage5_d_walk_list(void) { return overlay_bytes(WALK_LIST); }
uint8_t stage5_d_next_attack(uint8_t row) { return byte_at(NEXT_ATTACKS + row); }
const uint8_t *stage5_d_slash_list(void) { return overlay_bytes(SLASH_LIST); }
uint8_t stage5_d_slash_speed(uint8_t facing) { return byte_at(SLASH_SPEEDS + facing); }
const uint8_t *stage5_d_backstep_list(void) { return overlay_bytes(BACKSTEP_LIST); }
uint8_t stage5_d_backstep_speed(uint8_t facing) { return byte_at(BACKSTEP_SPEEDS + facing); }
uint8_t stage5_d_thrust_speed(uint8_t facing) { return byte_at(THRUST_SPEEDS + facing); }
const uint8_t *stage5_d_thrust_list(void) { return overlay_bytes(THRUST_LIST); }
const uint8_t *stage5_d_throw_list(void) { return overlay_bytes(THROW_LIST); }
uint8_t stage5_d_attack_pause(uint8_t row) { return byte_at(ATTACK_PAUSES + row); }
const uint8_t *stage5_d_rain_list(void) { return overlay_bytes(RAIN_LIST); }
uint8_t stage5_d_rain_count(uint8_t row) { return byte_at(RAIN_COUNTS + row); }
uint8_t stage5_d_rain_speed(uint8_t row, unsigned k) { return byte_at(RAIN_SPEEDS + row * 2u + k); }
TileWord stage5_d_strip_place(unsigned strip) { return tile_word_of(word_at(STRIP_PLACES + strip * 2u)); }
uint8_t stage5_d_dagger_speed(uint8_t facing) { return byte_at(DAGGER_SPEEDS + facing); }
const uint8_t *stage5_d_dagger_list(void) { return overlay_bytes(DAGGER_LIST); }

uint8_t stage5_d_dagger_box(uint8_t row, unsigned k)
{
    return byte_at(DAGGER_BOXES + (uint8_t)(row * BOX_BYTES) + k);
}

uint16_t stage5_d_hop_speed(uint8_t facing) { return word_at(HOP_SPEEDS + facing * 2u); }

uint8_t stage5_d_shield_box(uint8_t row, unsigned k)
{
    return byte_at(SHIELD_BOXES + (uint8_t)(row * BOX_BYTES) + k);
}

uint8_t stage5_d_wait(uint8_t argument) { return byte_at(WAITS + argument); }

const uint8_t *stage5_d_walk_pause_list(uint8_t argument)
{
    return overlay_bytes(word_at(WALK_PAUSE_LISTS + argument * 2u));
}
